#include "i2c_core_shadow_model.hh"

namespace {

constexpr std::uint16_t counter_mask = 0x3ff;

}

void I2cCore::reset() {
    state_ = State{};
}

I2cCore::Sample I2cCore::sample(const State& state, const Inputs& inputs) {
    const bool voting = inputs.select && state.phase >= Phase::Bit7 && state.phase <= Phase::Ack;
    const auto ones = static_cast<std::uint16_t>((state.ones + inputs.sda_in) & counter_mask);
    const auto zeros = static_cast<std::uint16_t>((state.zeros + !inputs.sda_in) & counter_mask);
    const bool bit = voting && inputs.scl_in ? ones > zeros : state.rx_bit;
    return {ones, zeros, voting, bit};
}

I2cCore::Outputs I2cCore::evaluate(const Inputs& inputs) const {
    const State& state = state_;
    const bool tx = inputs.select && inputs.tx_rx_n;
    const bool rx = inputs.select && !inputs.tx_rx_n;
    const bool rxbuf_sample = rx && state.baud_tick && state.phase == Phase::Bit0;
    const auto rx_data = static_cast<std::uint8_t>(
        rxbuf_sample ? (state.rx_shift << 1) | sample(state, inputs).bit : 0);
    const bool drive_rx_stop = rx && !inputs.hold_line_release_n &&
                               !inputs.hold_line_rx_mode && state.phase == Phase::Stop;

    return {
        rx_data,
        state.ack,
        state.tx_overrun,
        state.rx_overrun,
        tx && inputs.interrupt_en && state.tx_interrupt,
        rx && inputs.interrupt_en && state.rx_interrupt,
        state.ready,
        rxbuf_sample,
        state.stop_bit_error,
        state.busy,
        inputs.select && !state.scl_released,
        (tx || drive_rx_stop || state.rx_ack) && !state.sda_released
    };
}

I2cCore::Phase I2cCore::next_phase(const State& state, const Inputs& inputs, bool tx, bool rx) {
    if (state.phase == Phase::Idle) {
        const bool start_tx = tx && state.tx_full;
        const bool start_rx = rx && !state.rx_bit && inputs.hold_line_rx_mode;
        return start_tx || start_rx ? Phase::WaitForTick : Phase::Idle;
    }

    if (!state.baud_tick) {
        return tx || rx ? state.phase : Phase::Idle;
    }

    if (state.phase == Phase::Stop) {
        return state.tx_full || inputs.hold_line_rx_mode ? Phase::Start : Phase::Idle;
    }

    return static_cast<Phase>(static_cast<unsigned>(state.phase) + 1);
}

void I2cCore::step_clock(const State& state, State& next, const Inputs& inputs,
                         bool enabled, bool baud_enabled) {
    const unsigned baud_div = inputs.baud_div & counter_mask;
    const unsigned scl_period = baud_div + 1;
    const unsigned high_cycles = ((scl_period + 1) >> 1) | 1;
    const unsigned low_cycles = (scl_period - high_cycles) & counter_mask;
    const unsigned full_count = state.clock_phase == ClockPhase::Idle
        ? ((baud_div - 1) & counter_mask) >> 1 : high_cycles - 1;
    const bool timer_full = baud_enabled && state.scl_counter == full_count;
    const bool timer_half = baud_enabled && state.scl_counter == (low_cycles >> 1);
    const bool clock_window = state.phase >= Phase::Start;
    const bool stopping = state.phase == Phase::Stop;

    const bool clear_counter = (state.phase == Phase::Idle && state.scl_counter != 0) ||
                               (state.clock_phase == ClockPhase::FirstLow && timer_half);
    const bool run_counter = clock_window &&
        (state.clock_phase != ClockPhase::LastLow || stopping || state.baud_tick);

    if (clear_counter || run_counter) {
        next.scl_counter = clear_counter || timer_full ? 0 : (state.scl_counter + 1) & counter_mask;
    }

    switch (state.clock_phase) {
    case ClockPhase::Idle:
        next.scl_released = !state.line_held;
        if (!stopping && clock_window && timer_full) {
            next.clock_phase = ClockPhase::FirstLow;
        }
        break;
    case ClockPhase::FirstLow:
        next.scl_released = false;
        if (timer_half) {
            next.clock_phase = state.phase == Phase::Start || stopping
                ? ClockPhase::LastLow : ClockPhase::High;
        }
        break;
    case ClockPhase::High:
        next.scl_released = true;
        if (timer_full) {
            next.clock_phase = ClockPhase::LastLow;
        }
        break;
    case ClockPhase::LastLow:
        next.scl_released = false;
        if (stopping && enabled &&
            (inputs.tx_rx_n ? !state.tx_full : !inputs.hold_line_rx_mode)) {
            if (timer_half) {
                next.clock_phase = ClockPhase::Idle;
            }
        } else if (state.baud_tick) {
            next.clock_phase = ClockPhase::FirstLow;
        }
        break;
    }

    if (!enabled && next.clock_phase == state.clock_phase) {
        next.clock_phase = ClockPhase::Idle;
    }

    const bool begin_hold = !state.line_held && state.clock_phase == ClockPhase::FirstLow;
    const bool end_hold = !inputs.hold_line_release_n &&
        state.phase != Phase::WaitForTick && state.phase != Phase::Start;
    if (begin_hold || end_hold) {
        next.line_held = inputs.hold_line_release_n;
    }
}

void I2cCore::step(const Inputs& inputs) {
    const State& state = state_;
    State next = state;
    const bool tx = inputs.select && inputs.tx_rx_n;
    const bool rx = inputs.select && !inputs.tx_rx_n;
    const bool idle = state.phase == Phase::Idle;
    const bool stopping = state.phase == Phase::Stop;
    const bool baud_enabled = tx || (rx && !idle);
    const bool reload_baud = baud_enabled && state.baud_counter == 0;
    const bool load_tx = state.tx_full && (idle || (stopping && state.baud_tick));
    const bool clear_tx = tx && load_tx;
    const bool shift_rx = rx && state.baud_tick;
    const bool rxbuf_sample = shift_rx && state.phase == Phase::Bit0;
    const bool ready_fell = !state.ready && state.previous_ready;
    const Sample received = sample(state, inputs);

    next.phase = next_phase(state, inputs, tx, rx);
    next.baud_tick = reload_baud;
    if (inputs.baud_updated || reload_baud || !baud_enabled) {
        next.baud_counter = inputs.baud_div & counter_mask;
    } else {
        next.baud_counter = state.baud_counter - 1;
    }

    next.tx_full = inputs.data_updated || (state.tx_full && !clear_tx);
    if (load_tx) {
        next.tx_shift = inputs.tx_data;
    } else if (state.baud_tick && state.phase > Phase::Start) {
        next.tx_shift = static_cast<std::uint8_t>((state.tx_shift << 1) | 1);
    }

    if (stopping) {
        next.sda_released = inputs.hold_line_release_n || state.tx_full;
    } else if (rx) {
        next.sda_released = !state.rx_ack;
    } else if (state.phase >= Phase::Start) {
        next.sda_released = state.phase != Phase::Start && (state.tx_shift & 0x80) != 0;
    } else {
        next.sda_released = true;
    }

    next.ones = received.voting && inputs.scl_in ? received.ones : 0;
    next.zeros = received.voting && inputs.scl_in ? received.zeros : 0;
    if (inputs.scl_in) {
        next.rx_sync = inputs.sda_in;
        next.rx_bit = received.voting ? received.bit : state.rx_sync;
    }
    if (shift_rx && !idle) {
        next.rx_shift = static_cast<std::uint8_t>(((state.rx_shift << 1) | received.bit) & 0x7f);
    }

    next.rx_full = rxbuf_sample || (state.rx_full && !inputs.rx_data_read);
    if (state.baud_tick) {
        next.rx_ack = rxbuf_sample && !inputs.receive_mode_ack;
    }

    next.ack_delay1 = state.phase == Phase::Ack && inputs.scl_in;
    next.ack_delay2 = state.ack_delay1;
    if (state.ack_delay2 || inputs.clear_ack) {
        next.ack = !inputs.clear_ack && !received.bit;
    }

    const bool tx_overrun = state.tx_full && !clear_tx && inputs.data_updated;
    const bool rx_overrun = state.rx_full && rxbuf_sample && !inputs.rx_data_read;
    next.tx_overrun = tx_overrun || (state.tx_overrun && !inputs.clear_tx_overrun);
    next.rx_overrun = rx_overrun || (state.rx_overrun && !inputs.clear_rx_overrun);
    next.previous_ready = state.ready;
    if (state.baud_tick) {
        next.ready = state.phase == Phase::Ack;
    }

    next.tx_interrupt = tx && inputs.interrupt_en &&
        (ready_fell || (state.tx_interrupt && !inputs.clear_tx_interrupt));
    next.rx_interrupt = rx && inputs.interrupt_en &&
        (ready_fell || (state.rx_interrupt && !inputs.clear_rx_interrupt));
    if (ready_fell) {
        next.busy = false;
    } else if (state.phase > Phase::Idle && state.phase < Phase::Ack) {
        next.busy = true;
    }

    step_clock(state, next, inputs, inputs.select, baud_enabled);
    if (inputs.scl_in && inputs.sda_in != state.previous_sda) {
        next.stop_seen = inputs.sda_in;
        if (!inputs.sda_in) {
            next.stop_bit_error = !state.stop_seen;
        }
    }
    next.previous_sda = inputs.sda_in;
    state_ = next;
}
