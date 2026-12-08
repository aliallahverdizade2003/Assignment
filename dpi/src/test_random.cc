#include "test_random.hh"
#include "log.hh"
#include <algorithm>
#include <memory>
#include <math.h>

namespace test_status {
  extern bool test_failed;
}

TestRandom::TestRandom() {
  for(size_t i = 0; i < kNumberOfLines; i++) {
    scrambler[i].reset(new Scrambler);
  }
}

TestRandom::~TestRandom() {}

void TestRandom::Interface(uint32_t sim_time, uint32_t& output_signals) {
  this->sim_time = sim_time;
  runned_once = true;
  GenClock();
  GenReset();
  GenData();
  DriveSignals();
  output_signals = output_array[0];
  global_counter++;
}

void TestRandom::SetSeed(uint32_t seed) {
  srand(seed);
  rx_delay_rng.seed(seed);
  hold_reset = rand() % kMaxHoldReset + 100;
  uint32_t dc = rand() % 20;
  // skew[0] = rand() % 20 + dc; // [dc, dc+20]
  skew[0] = 0;
  VLOG(0, "Info: skew = (%d)\n", skew[0]);
  clk_sweep_speed = 0;
}

int TestRandom::ClockJitter(int jitter) {
  if(kExtremeCaseMode == ExtremeCase::SETUP) {
    return jitter;
  } else if(kExtremeCaseMode == ExtremeCase::HOLD) {
    return -jitter;
  }
  return (rand() % (2*jitter+1)) - jitter;
}

logic TestRandom::GenCdrClock(uint32_t tick, uint32_t half_period, int jitter) {
  tx_sample_plan = 0;
  if(tick == 0) {
    next_cdr_edge = ClockEdgeOffset(half_period, jitter);
  }

  if(tick == next_cdr_edge) {
    cdr_fstclk ^= 1;
    // Choose the next DDR launch edge now so this bit can be sampled at its midpoint.
    const uint32_t next_half_period = tick - tick % half_period + half_period;
    next_cdr_edge = next_half_period + ClockEdgeOffset(half_period, jitter);

    // Edge spacing in bang ticks, sampled with a delay of half that spacing.
    tx_sample_plan = ((next_cdr_edge - tick) << 2) | (cdr_fstclk << 1) | 1;
  }
  return cdr_fstclk;
}

logic TestRandom::GenQuadsClock(uint32_t tick, uint32_t half_period, int jitter) {
  return GenJitteredClock(quads_clk, next_quads_edge, tick, half_period, jitter);
}

int TestRandom::GenRxOffset(int max_delay_ps) {
  return std::uniform_int_distribution<int>(-max_delay_ps, max_delay_ps)(rx_delay_rng);
}

int TestRandom::ClockEdgeOffset(uint32_t half_period, int jitter) {
  // Keep one edge strictly inside each half-period.
  const int center = half_period / 2;
  jitter = std::max(0, std::min(jitter, center - 1));
  return center + (jitter > 0 ? ClockJitter(jitter) : 0);
}

logic TestRandom::GenJitteredClock(logic& clock, uint32_t& next_edge, uint32_t tick,
                                  uint32_t half_period, int jitter) {
  if((tick % half_period) == 0) {
    next_edge = tick + ClockEdgeOffset(half_period, jitter);
  }

  if(tick == next_edge) {
    clock ^= 1;
  }
  return clock;
}

void TestRandom::GenNonIdealClock(logic& clk, int id, int jitter, double sweep_speed, uint32_t period) {
  if(random_clk_delay.find(id) == random_clk_delay.end()) {
    random_clk_delay[id] = 0;
  }
  if(fix_clk_delay.find(id) == fix_clk_delay.end()) {
    fix_clk_delay[id] = 0;
  }
  if(skip_one_edge_delay.find(id) == skip_one_edge_delay.end()) {
    skip_one_edge_delay[id] = 0;
  }
  if(clk_posedge.find(id) == clk_posedge.end()) {
    clk_posedge[id] = false;
  }
  if(clk_negedge.find(id) == clk_negedge.end()) {
    clk_negedge[id] = false;
  }
  if(sweep_memory.find(id) == sweep_memory.end()) {
    sweep_memory[id] = 0.0;
  }

  clk_posedge[id] = false;
  clk_negedge[id] = false;
  if(IsModeEqualZero((global_counter + random_clk_delay[id] + fix_clk_delay[id]), period)) {
    if(skip_one_edge_delay[id]) {
      skip_one_edge_delay[id] = false;
    } else {
      sweep_memory[id] += sweep_speed;
      clk = !clk;
      if(clk) {
        int nxt_random_clk_delay = ClockJitter(jitter);

        if((nxt_random_clk_delay + std::floor(sweep_memory[id])) < random_clk_delay[id]) {
          skip_one_edge_delay[id] = true;
        }
        clk_posedge[id] = true;
        random_clk_delay[id] = nxt_random_clk_delay;
        fix_clk_delay[id] += std::floor(sweep_memory[id]);
        if(sweep_memory[id] > 1.0) {
          sweep_memory[id] = std::max(0.0, sweep_memory[id]-1.0);
        }
      } else {
        clk_negedge[id] = true;
      }
    }
  }
}

void TestRandom::GenClock() {

  GenNonIdealClock(cdr_fstclk, 0 /*id*/, kCdrClockJitter, sweep_value[0], kSourceClockDiv /*period*/); // jitter
  GenNonIdealClock(quads_clk, 1 /*id*/, kQuadsClockJitter, sweep_value[1], kClockRatio*kSourceClockDiv /*period*/); // jitter

  true_fastclk_posedge = false;
  true_fastclk_negedge = false;
  if(IsModeEqualZero(global_counter, kSourceClockDiv)) {
    true_fastclk = !true_fastclk;
    if(true_fastclk) {
      true_fastclk_posedge = true;
      true_fastclk_posedge_cntr++;
      true_fastclk_posedge_cntr %= 10;
    } else {
      true_fastclk_negedge = true;
    }
  }
}

void TestRandom::GenReset() {
  if(hold_reset > 0) {
    hold_reset--;
    por_n = 0;
  } else {
    por_n = 1;
  }
}

void TestRandom::GenData() {
  if(working_counter >= (kMinWorkingInterval * kSourceClockDiv)) {
    // hold at least for one clk_d period
    hold_init = (rand() % ((kMaxHoldReset - kClockRatio) * kSourceClockDiv * 2)) + (kClockRatio * kSourceClockDiv * 2);
    hold_lead_lag_init = static_cast<int>((rand() % (4 * kClockRatio * kSourceClockDiv)))
      - static_cast<int>((kClockRatio * kSourceClockDiv)) * 2;
    release_lead_lag_init = static_cast<int>((rand() % (4 * kClockRatio * kSourceClockDiv)))
      - static_cast<int>((kClockRatio * kSourceClockDiv)) * 2;
    VLOG(3, "Debug: hold_init = %d, hold_lead_lag_init = %d, release_lead_lag_init = %d\n",
      hold_init, hold_lead_lag_init, release_lead_lag_init);
    working_counter = 0;
  }

  if((true_fastclk_posedge_cntr == 1) && true_fastclk_posedge) {
    send_cntr++;
    GenSendData();
    for(uint32_t i = 0; i < kNumberOfLines; i++) {
      data_to_be_sent[i] = scrambler[i]->Encode(send_data[i], send_cntr, (send_cntr >= 2));
    }
  }

  for(uint32_t i = 0; i < kNumberOfLines; i++) {
    if((tx_bit_cntr[i] == 0) && !set_tx_data[i]) {
      uint64_t going_to_send_data = 
        (static_cast<uint64_t>(scrambler[i]->BitReverse(data_to_be_sent[i], 20)) << skew[i]) |
          (tx_data_out[i] >> 20);
      tx_data_out[i] = going_to_send_data;
      set_tx_data[i] = true;
    }
  }

  if(true_fastclk_posedge || true_fastclk_negedge || (center_align_cntr[0] != 0)) {
    GenTx(0, kStreamLaneJitter); // jitter
  }
}

void TestRandom::GenSendData() {
  // send_data[0]++;
  send_data[0] = ~send_data[0];
}

void TestRandom::GenTx(size_t line, int max_jitter) {
  if(center_align_cntr[line] == 0) {
    if(kExtremeCaseMode == ExtremeCase::NONE) {
      stream_lane_jitter[line] = (rand() % (2*max_jitter+1)) - max_jitter;
    } else if (kExtremeCaseMode == ExtremeCase::SETUP) {
      stream_lane_jitter[line] = max_jitter;
    } else if (kExtremeCaseMode == ExtremeCase::HOLD) {
      stream_lane_jitter[line] = -max_jitter;
    }
  }

  center_align_cntr[line]++;
  if(center_align_cntr[line] >= ((kSourceClockDiv/2) + stream_lane_jitter[line])) {
    set_tx_data[line] = false;
    rx_stream_lane[line] = ((tx_data_out[line] >> tx_bit_cntr[line]) & 0x01);
    tx_bit_cntr[line]++;
    if(tx_bit_cntr[line] >= 20) {
      tx_bit_cntr[line] = 0;
    }
    center_align_cntr[line] = 0;
  }
}

void TestRandom::DriveSignals() {
  output_array[0] = 0;
  output_array[0] |= (0x01 & por_n);
  output_array[0] |= ((0x01 & quads_clk) << 1);
  output_array[0] |= ((0x01 & quads_pll_lock) << 2);
  output_array[0] |= ((0x01 & rx_stream_lane[0]) << 3);
  output_array[0] |= ((0x01 & vsel) << 4);
  output_array[0] |= ((0x01 & cdr_fstclk) << 5);
  output_array[0] |= ((0x01 & cdr_lock) << 6);

  // output_array[1] = 0;
  // for(int i = 0; i < 32; i++) {
  //   output_array[1] |= (0x01 & quads[i]) << i;
  // }
}

inline bool TestRandom::IsModeEqualZero(uint32_t clock, uint32_t div) {
  return ((clock % div) == 0);
}

bool TestRandom::IsRunnedOnce() {
  return runned_once;
}
