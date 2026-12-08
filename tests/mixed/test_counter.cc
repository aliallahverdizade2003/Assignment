#include "test_counter.hh"

#include "log.hh"
#include <math.h>
#include <svdpi.h>

#define BETWEEN(cntr, a, b) (((cntr) >= (a)) && ((cntr) < (b)))
static const uint32_t kNumberOfCntrToPass = 500000;

#ifdef USE_CPP_RANDOM_CLOCK
static const uint32_t kBangClockScale = 4;
static const uint32_t kQuadsHalfPeriod = 10; // 1.25 ns at 125 ps per tick
#else
static const uint32_t kBangClockScale = 1;
#endif

#define QUAD_COUNT 8

uint32_t Cs_Activated_Delay[QUAD_COUNT];
uint32_t Pads_driving_strength[QUAD_COUNT];
uint32_t Output_phase[QUAD_COUNT];
uint32_t Input_phase[QUAD_COUNT];
uint32_t SPI_clkDiv[QUAD_COUNT];
uint32_t Cs_Active_Level[QUAD_COUNT];
uint32_t Reserved[QUAD_COUNT];
uint32_t Byte_num[QUAD_COUNT];
uint32_t SPI_clkInv[QUAD_COUNT];
uint32_t Mode[QUAD_COUNT];
uint32_t OE[QUAD_COUNT];

uint32_t Clock_driving_strength;
uint32_t Debug_select;
uint32_t Reserved3;

extern "C" void params_init(const svOpenArrayHandle ptr) {
    const int* input_array = static_cast<const int*>(svGetArrayPtr(ptr));
    for (int k = 0; k < QUAD_COUNT; k++) {
        OE[k] = input_array[k] & 0x1UL;
        Mode[k] = (input_array[k] & 0x6UL) >> 1;
        SPI_clkInv[k] = (input_array[k] & 0x8UL) >> 3;
        Byte_num[k] = (input_array[k] & 0x3f0UL) >> 4;
        Reserved[k] = (input_array[k] & 0x400UL) >> 10;
        Cs_Active_Level[k] = (input_array[k] & 0x800UL) >> 11;
        SPI_clkDiv[k] = (input_array[k] & 0xff000UL) >> 12;
        Input_phase[k] = (input_array[k] & 0x3ff00000UL) >> 20;
        Output_phase[k] = (input_array[k] & 0xc0000000UL) >> 30;
    }
    Output_phase[0] |= (input_array[8] & 0xffUL) << 2;
    Output_phase[1] |= ((input_array[8] & 0xff00UL) >> 8) << 2;
    Output_phase[2] |= ((input_array[8] & 0xff0000UL) >> 16) << 2;
    Output_phase[3] |= ((input_array[8] & 0xff000000UL) >> 24) << 2;
    Output_phase[4] |= (input_array[9] & 0xffUL) << 2;
    Output_phase[5] |= ((input_array[9] & 0xff00UL) >> 8) << 2;
    Output_phase[6] |= ((input_array[9] & 0xff0000UL) >> 16) << 2;
    Output_phase[7] |= ((input_array[9] & 0xff000000UL) >> 24) << 2;
    for (int k = 0; k < QUAD_COUNT; k++) {
      Pads_driving_strength[k] = (input_array[10] >> (k * 4)) & 0xfUL;
      Cs_Activated_Delay[k] = (input_array[11] >> (k * 4)) & 0xfUL;
    }
    Clock_driving_strength = input_array[12] & 1;
    Debug_select = (input_array[12] >> 1) & 0x3;
    Reserved3 = (input_array[12] >> 3) & 0x1F;

    for (int k = 0; k < QUAD_COUNT; k++) {
      printf("Mode[%d] = %d\n", k, Mode[k]);
      printf("OE[%d] = %d\n", k, OE[k]);
      printf("SPI_clkInv[%d] = %d\n", k, SPI_clkInv[k]);
      printf("Byte_num[%d] = %d\n", k, Byte_num[k]);
      printf("Cs_Active_Level[%d] = %d\n", k, Cs_Active_Level[k]);
      printf("SPI_clkDiv[%d] = %d\n", k, SPI_clkDiv[k]);
      printf("Input_phase[%d] = %d\n", k, Input_phase[k]);
      printf("Output_phase[%d] = %d\n", k, Output_phase[k]);
      printf("Pads_driving_strength[%d] = %d\n", k, Pads_driving_strength[k]);
      printf("Cs_Activated_Delay[%d] = %d\n\n", k, Cs_Activated_Delay[k]);
    }
    printf("Clock_driving_strength = %d\n",Clock_driving_strength);
    printf("Debug_select = %d\n",Debug_select);
    printf("Reserved3 = %d\n\n", Reserved3);
}

TestCounter::TestCounter() {
  SetTimeout(200000000 * kBangClockScale);
  SetCritical();
  logger::SetLogLvl(1);
  lane_num = 1;
  fast_true_clk_div = 2 * kBangClockScale;
  fast_clk_div = 2 * kBangClockScale;
}

TestCounter::state_t TestCounter::Interface(const int* i_array, int** o_array) {
  ClockGen();
#ifdef USE_CPP_RANDOM_CLOCK
  // The existing DPI word carries two clock jitter bytes and the RX delay.
  const uint32_t timing = static_cast<uint32_t>(i_array[0]);
  const int cdr_jitter = timing & 0xFF;
  const int quads_jitter = (timing >> 8) & 0xFF;
  const int rx_delay_ps = timing >> 16;
  const bool rx_lookahead = rx_delay_ps > 0 && clk_cntr % fast_true_clk_div == fast_true_clk_div / 2;
  signals.clk10x = random_clock.GenCdrClock(clk_cntr, fast_clk_div, cdr_jitter);
  output_array[2] = random_clock.TxSamplePlan();

  // The first bang tick is at 62.5 ps with CDR jitter, or 250 ps otherwise.
  const uint32_t quads_start_tick = cdr_jitter > 0 ? 4 : 3;
  if(quads_jitter > 0 && clk_cntr >= quads_start_tick) {
    signals.quads_clk = random_clock.GenQuadsClock(clk_cntr - quads_start_tick,
                                                 kQuadsHalfPeriod, quads_jitter);
  }
#endif
  clk_cntr++;
  *o_array = output_array;

  // hold reset
  if(BETWEEN(clk_cntr, 1, 40 * kBangClockScale + 1)) {
    reset = 1;
  } else {
    reset = 0;
  }

  if(!reset) {
    if(clk_posedge) {
      if(wait_cntr == 0) {
        send_cntr++;
        SendDataGen();
        data_out_ser[0] = scrambler[0].Encode(send_data[0], send_cntr, (send_cntr >= 2));
      } else {
        wait_cntr--;
      }
    }
  }

  if(!reset) {
    TxGenerate();
  }
  VLOG(4, "Trickbox: reset = %d, data_out_ser = %05x, tx_bit_cntr[0] = %d, tx_data_out = %05x", reset, 
    data_out_ser, tx_bit_cntr[0], tx_data_out);
  VLOG(4, ", clk_posedge = %d\n", clk_posedge);

  // register ser out
  for(uint32_t i = 0; i < lane_num; i++) {
    if(tx_bit_cntr[i] == 0) {
      tx_data_out[i] = scrambler[i].BitReverse(data_out_ser[i], 20);
    }
  }
  DriveSignals();

#ifdef USE_CPP_RANDOM_CLOCK
  output_array[1] = 0;
  if(rx_lookahead) {
    // Peek at the upcoming bit while it is still possible to launch it early.
    const int next_bit = (tx_data_out[0] >> tx_bit_cntr[0]) & 1;
    const int offset = random_clock.GenRxOffset(rx_delay_ps);
    output_array[1] = ((rx_delay_ps + offset) << 2) | (next_bit << 1) | 1;
  }
#endif

  if(clk_pos_cntr < kNumberOfCntrToPass) {
    return state_t::RUNNING;
  } else {
    return state_t::PASSED;
  }
}

void TestCounter::ClockGen() {
  true_clk10x_posedge = false;
  clk_posedge = false;
  true_clk10x_negedge = false;

  if((clk_cntr % fast_true_clk_div) == 0) {
    if(signals.true_clk10x == 0) {
      true_clk10x_posedge = true;
    } else {
      true_clk10x_negedge = true;
    }
    signals.true_clk10x ^= 1;
  }
#ifndef USE_CPP_RANDOM_CLOCK
  if((clk_cntr % fast_clk_div) == 0) {
    signals.clk10x ^= 1;
  }
#endif
  if((clk_cntr % (20 * kBangClockScale)) == 0) {
    if(signals.clk == 0) {
      clk_posedge = true;
      clk_pos_cntr++;
    }
    signals.clk ^= 1;
  }
}

void TestCounter::DriveSignals() {
  output_array[0] = 0;
  output_array[0] |= signals.clk;
  output_array[0] |= (signals.clk10x << 1);
  output_array[0] |= (signals.rx     << 2);
  output_array[0] |= (signals.quads_clk << 3);
}

void TestCounter::TxGenerate() {
  if(true_clk10x_posedge || true_clk10x_negedge) {
    signals.rx = 0;
    for(uint32_t i = 0; i < lane_num; i++) {
      signals.rx |= ((tx_data_out[i] >> tx_bit_cntr[i]) & 0x01) << i;

      tx_bit_cntr[i]++;
      if(tx_bit_cntr[i] >= 20) {
        tx_bit_cntr[i] = 0;
      }
    }
  }
}

static uint32_t spi_counter_edge_400M[QUAD_COUNT]{};
static bool spi_x_on_the_fly[QUAD_COUNT]{};
static uint32_t spi_bit_counter[QUAD_COUNT]{};
static uint32_t pattern_bit_counter[QUAD_COUNT]{};
static uint32_t wait_counter[QUAD_COUNT]{};

static uint32_t _data_3{};
extern bool g_locked;

void TestCounter::SendDataGen() {
  const uint32_t _DATA = 0xdeadbeefUL;
  static bool _flag_0 = true;
  static int32_t _counter_0 = 31L;
  static int32_t _counter_1 = 31L;
  static int32_t _counter_2 = 30L;
  uint32_t _data_0 = (_DATA & (1UL << _counter_0))? 0xffffUL : 0x0UL;
  uint32_t _data_1 = (_DATA & (1UL << _counter_1))? 0xffffUL : 0x0UL;
  uint32_t _data_2 = 0UL;
  for (int i = 0; i < 8; i++) {
    _data_2 |= ((_DATA & (3UL << _counter_2)) >> _counter_2) << (2 * i);
  }
  if (_flag_0) {
    _flag_0 = false;
  } else {
    _flag_0 = true;
    if (--_counter_0 < 0L) {
      _counter_0 = 31L;
    }
  }
  if (--_counter_1 < 0L) {
    _counter_1 = 31L;
  }
  _counter_2 -= 2;
  if (_counter_2 < 0L) {
    _counter_2 = 30L;
  }
  send_data[0] = 0;
  for (int i = 0; i < 8; i++) {
    if (Mode[i] == 0) {
      send_data[0] |= (_data_0 & (3UL << (2 * i)));
    } else if (Mode[i] == 1) {
      send_data[0] |= (_data_1 & (3UL << (2 * i)));
    } else if (Mode[i] == 2) {
      send_data[0] |= (_data_2 & (3UL << (2 * i)));
    } else {
      if (spi_x_on_the_fly[i]) {
          if (SPI_clkDiv[i] == 1) {
            send_data[0] |= (_data_3 & (3UL << (2 * i)));
            //printf("TrickBox Info: sending 2 data bit %x\n", (_data_3 & (3UL << (2 * i))) >> (2 * i));
          } else {
            send_data[0] |= (_data_3 & (1UL << (2 * i)));
            send_data[0] |= (_data_3 & (1UL << (2 * i))) << 1UL;
            //printf("TrickBox Info: sending 1 data bit %x\n", (_data_3 & (1UL << (2 * i))) >> (2 * i));
          }
      } else if (g_locked) {
        if (wait_counter[i]++ == 8) {
          wait_counter[i] = 0;
          spi_x_on_the_fly[i] = true;
          send_data[0] |= (2UL << (2 * i));
          //printf("TrickBox Info: sending start bit\n");
        }
      }
    }
  }
}

extern "C" void trick_box_400M_interface() {
    static bool first_time = true;
    if (first_time) {
        first_time = false;
        for (int k = 0; k < QUAD_COUNT; k++) {
            spi_counter_edge_400M[k] = 0UL;
            spi_x_on_the_fly[k] = false;
            spi_bit_counter[k] = 0UL;
            pattern_bit_counter[k] = 0UL;
            wait_counter[k] = 0UL;
        }
    }
    for (int k = 0; k < QUAD_COUNT; k++) {
        if (Mode[k] == 3) {
            if (spi_x_on_the_fly[k]) {
                if ((spi_counter_edge_400M[k]++ % (SPI_clkDiv[k] * 4)) == 0) {
                    if (spi_bit_counter[k]++ == (Byte_num[k] * 8)) {
                        spi_x_on_the_fly[k] = false;
                        spi_bit_counter[k] = 0UL;
                        spi_counter_edge_400M[k] = 0UL;
                    } else {
                        uint32_t _bit_num = 31 - (pattern_bit_counter[k] % 32);
                        pattern_bit_counter[k]++;
                        uint32_t _temp = _data_3 & (3UL << (2 * k));
                        _temp = (_temp << 1) & (3UL << (2 * k));
                        _temp |= (((0xdeadbeefUL & (1UL << _bit_num)) >> _bit_num) << (2 * k));
                        //printf("TrickBox Info: sending 1 bit %x counter %d line %d\n", ((0xdeadbeefUL & (1UL << _bit_num)) >> _bit_num), pattern_bit_counter[k], k);
                        _data_3 &= ~(3UL << (2 * k));
                        _data_3 |= _temp;
                    }
                }
            }
        }
    }
}
