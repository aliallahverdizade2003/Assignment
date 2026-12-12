#ifndef TEST_RANDOM_HH
#define TEST_RANDOM_HH

#include <map>
#include <memory>
#include <cstdlib>
#include <iostream>
#include <random>
#include "scrambler.hh"

typedef uint8_t logic;
typedef uint32_t logicArray;

class TestRandom {
  public:
    explicit TestRandom();
    ~TestRandom();

    void Interface(uint32_t sim_time, uint32_t& output_signals);
    void SetSeed(uint32_t seed);
    logic GenCdrClock(uint32_t tick, uint32_t half_period, int jitter);
    int TxSamplePlan() const { return tx_sample_plan; }
    logic GenQuadsClock(uint32_t tick, uint32_t half_period, int jitter);
    int GenRxOffset(int max_delay_ps);
    bool IsRunnedOnce();

  private:
    int ClockJitter(int jitter);
    int ClockEdgeOffset(uint32_t half_period, int jitter);
    logic GenJitteredClock(logic& clock, uint32_t& next_edge, uint32_t tick,
                           uint32_t half_period, int jitter);
    void GenNonIdealClock(logic& clk, int id, int jitter, double sweep_speed, uint32_t period);
    void GenClock();
    void GenReset();
    void GenData();
    void GenTx(size_t line, int max_jitter);
    void GenSendData();
    void DriveSignals();

    inline bool IsModeEqualZero(uint32_t clock, uint32_t div);

  private:
    enum class ExtremeCase {NONE, SETUP, HOLD};

  public:
    static const uint32_t kNumberOfLines = 1;
    static const uint32_t kWidth = 8;
    static const uint32_t kClockRatio = 10;
    static const uint32_t kSourceClockDiv = 10;
    static const uint32_t kMaxHoldReset = 100;
    static const uint32_t kMinWorkingInterval = 1000;
    static const uint32_t kSweepInterval = 6000;
    static const uint32_t kNonSweepInterval = kSweepInterval * 5;
    static const int kQuadsClockJitter = 2; // x 83p (resolution)
    static const int kCdrClockJitter = 1; // x 83p (resolution)
    static const int kStreamLaneJitter = 1; // x 83p (resolution)
    static const ExtremeCase kExtremeCaseMode = ExtremeCase::NONE;

  private:
    std::unique_ptr<Scrambler> scrambler[kNumberOfLines];
    logicArray data_to_be_sent[kNumberOfLines]{};
    logicArray send_data[kNumberOfLines]{};
    bool set_tx_data[kNumberOfLines]{};
    size_t center_align_cntr[kNumberOfLines]{};
    int stream_lane_jitter[kNumberOfLines]{};
    uint64_t tx_data_out[kNumberOfLines]{};
    size_t tx_bit_cntr[kNumberOfLines]{};
    size_t skew[kNumberOfLines]{};
    uint32_t send_cntr{};

    uint32_t global_counter{};
    std::map<int, bool> clk_posedge;
    std::map<int, bool> clk_negedge;
    bool true_fastclk{};
    size_t true_fastclk_posedge_cntr{};
    bool true_fastclk_posedge{};
    bool true_fastclk_negedge{};

    int clk_sweep_speed{};
    uint32_t sim_time{};
    uint32_t working_counter{};
    uint32_t hold_init{};
    int hold_lead_lag_init{};
    int release_lead_lag_init{};
    uint32_t hold_reset{};

    std::map<int, int> random_clk_delay;
    std::map<int, int> fix_clk_delay;
    std::map<int, bool> skip_one_edge_delay;
    std::map<int, double> sweep_memory;
    std::map<int, double> sweep_value;
    bool sweep_status{};

    bool runned_once{false};

    logic por_n{};
    logic quads_clk{};                      // clock
    uint32_t next_quads_edge{};
    std::minstd_rand rx_delay_rng;
    logic quads_pll_lock{};                 // data
    logic rx_stream_lane[kNumberOfLines]{}; // data
    logic vsel{};                           // data
    logic quads[32]{};                      // data
    logic cdr_fstclk{};                     // clock
    uint32_t next_cdr_edge{};
    int tx_sample_plan{};
    logic cdr_lock{1};                      // data

    int output_array[2];
};

#endif // TEST_RANDOM_HH
