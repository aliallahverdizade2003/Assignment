#ifndef I2C_CORE_SHADOW_MODEL_HH
#define I2C_CORE_SHADOW_MODEL_HH

#include <cstdint>

class I2cCore {
public:
    struct Inputs {
        std::uint16_t baud_div;
        std::uint8_t tx_data;
        bool clear_ack;
        bool clear_tx_overrun;
        bool clear_rx_overrun;
        bool clear_tx_interrupt;
        bool clear_rx_interrupt;
        bool clear_stop_bit_error;
        bool select;
        bool tx_rx_n;
        bool interrupt_en;
        bool master_slave_n;
        bool baud_updated;
        bool data_updated;
        bool rx_data_read;
        bool hold_line_rx_mode;
        bool hold_line_release_n;
        bool receive_mode_ack;
        bool scl_in;
        bool sda_in;
    };

    struct Outputs {
        std::uint8_t rx_data;
        bool ack;
        bool tx_overrun;
        bool rx_overrun;
        bool tx_interrupt;
        bool rx_interrupt;
        bool ready;
        bool rxbuf_sample;
        bool stop_bit_error;
        bool busy;
        bool scl_out_n;
        bool sda_out_n;
    };

    void reset();
    Outputs evaluate(const Inputs& inputs) const;
    void step(const Inputs& inputs);

private:
    enum class Phase : std::uint8_t {
        Idle, WaitForTick, Start, Bit7, Bit6, Bit5, Bit4, Bit3, Bit2, Bit1, Bit0, Ack, Stop
    };

    enum class ClockPhase : std::uint8_t { Idle, FirstLow, High, LastLow };

    struct State {
        Phase phase = Phase::Idle;
        ClockPhase clock_phase = ClockPhase::Idle;
        std::uint16_t baud_counter = 0;
        std::uint16_t scl_counter = 0;
        std::uint16_t ones = 0;
        std::uint16_t zeros = 0;
        std::uint8_t tx_shift = 0;
        std::uint8_t rx_shift = 0;
        bool baud_tick = false;
        bool tx_full = false;
        bool rx_full = false;
        bool rx_sync = true;
        bool rx_bit = true;
        bool rx_ack = false;
        bool ack = false;
        bool ack_delay1 = false;
        bool ack_delay2 = false;
        bool ready = false;
        bool previous_ready = false;
        bool busy = false;
        bool tx_overrun = false;
        bool rx_overrun = false;
        bool tx_interrupt = false;
        bool rx_interrupt = false;
        bool scl_released = true;
        bool sda_released = true;
        bool line_held = false;
        bool previous_sda = true;
        bool stop_seen = true;
        bool stop_bit_error = false;
    };

    struct Sample {
        std::uint16_t ones;
        std::uint16_t zeros;
        bool voting;
        bool bit;
    };

    static Phase next_phase(const State& state, const Inputs& inputs, bool tx, bool rx);
    static Sample sample(const State& state, const Inputs& inputs);
    static void step_clock(const State& state, State& next, const Inputs& inputs,
                           bool enabled, bool baud_enabled);

    State state_;
};

#endif
