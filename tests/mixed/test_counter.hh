#ifndef TEST_COUNTER_HH
#define TEST_COUNTER_HH

#include "test_template.hh"
#include "scrambler.hh"

#ifdef USE_CPP_RANDOM_CLOCK
#include "test_random.hh"
#endif

class TestCounter : public TestTemplate {
  public:
    explicit TestCounter();

    state_t Interface(const int* i_array, int** o_array) override;

  private:
    struct signals_t {
      int clk{};
      int clk10x{};
      int true_clk10x{};
      int rx{};
#ifdef USE_CPP_RANDOM_CLOCK
      int quads_clk{};
#endif
    };

  private:
    void DriveSignals();
    void ClockGen();
    void TxGenerate();
    void SendDataGen();

  private:
    static const uint32_t kMaxNumLanes = 1;

    uint32_t lane_num = 1;
    Scrambler scrambler[kMaxNumLanes];

#ifdef USE_CPP_RANDOM_CLOCK
  TestRandom random_clock;
#endif

    uint32_t fast_clk_div = 2;
    uint32_t fast_true_clk_div = 2;

    bool clk_posedge{};
    bool true_clk10x_posedge{};
    bool true_clk10x_negedge{};
    bool reset{};
    uint32_t wait_cntr = 0;

    int output_array[6]{};
    signals_t signals{};
    uint32_t clk_cntr{};
    uint32_t clk_pos_cntr{};
    uint32_t send_cntr = 0;
    uint32_t data_out_ser[kMaxNumLanes]{};
    uint32_t tx_data_out[kMaxNumLanes]{};
    uint32_t tx_bit_cntr[kMaxNumLanes]{};
    uint16_t send_data[kMaxNumLanes]{};

};

#endif // TEST_COUNTER_HH
