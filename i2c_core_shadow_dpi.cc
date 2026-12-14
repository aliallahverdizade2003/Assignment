#include "i2c_core_shadow_model.hh"

#include <cstdio>

namespace {

bool bit(unsigned int value, unsigned int position) {
    return ((value >> position) & 1u) != 0;
}

bool check(const char* name, unsigned int expected, unsigned int observed) {
    if (expected == observed) {
        return true;
    }

    std::fprintf(stderr, "I2C core shadow: %s expected 0x%x, observed 0x%x\n",
                 name, expected, observed);
    return false;
}

}

extern "C" void* i2c_core_shadow_init() {
    return new I2cCore;
}

extern "C" void i2c_core_shadow_reset(void* handle) {
    static_cast<I2cCore*>(handle)->reset();
}

extern "C" int i2c_core_shadow_interface(void* handle, unsigned int baud_and_data,
                                        unsigned int controls, unsigned int observed) {
    auto& model = *static_cast<I2cCore*>(handle);
    const I2cCore::Inputs inputs{
        static_cast<std::uint16_t>(baud_and_data >> 8),
        static_cast<std::uint8_t>(baud_and_data),
        bit(controls, 17),
        bit(controls, 16),
        bit(controls, 15),
        bit(controls, 14),
        bit(controls, 13),
        bit(controls, 12),
        bit(controls, 11),
        bit(controls, 10),
        bit(controls, 9),
        bit(controls, 8),
        bit(controls, 7),
        bit(controls, 6),
        bit(controls, 5),
        bit(controls, 4),
        bit(controls, 3),
        bit(controls, 2),
        bit(controls, 1),
        bit(controls, 0)
    };

    const auto expected = model.evaluate(inputs);
    bool match = check("rx_data", expected.rx_data, observed >> 11);
    match &= check("ack", expected.ack, bit(observed, 10));
    match &= check("tx_overrun", expected.tx_overrun, bit(observed, 9));
    match &= check("rx_overrun", expected.rx_overrun, bit(observed, 8));
    match &= check("tx_interrupt", expected.tx_interrupt, bit(observed, 7));
    match &= check("rx_interrupt", expected.rx_interrupt, bit(observed, 6));
    match &= check("ready", expected.ready, bit(observed, 5));
    match &= check("rxbuf_sample", expected.rxbuf_sample, bit(observed, 4));
    match &= check("stop_bit_error", expected.stop_bit_error, bit(observed, 3));
    match &= check("busy", expected.busy, bit(observed, 2));
    match &= check("scl_out_n", expected.scl_out_n, bit(observed, 1));
    match &= check("sda_out_n", expected.sda_out_n, bit(observed, 0));

    model.step(inputs);
    return match ? 0 : 1;
}

extern "C" void i2c_core_shadow_eos(void* handle) {
    delete static_cast<I2cCore*>(handle);
}
