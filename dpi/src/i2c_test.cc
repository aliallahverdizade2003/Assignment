#include "log.hh"
#include "i2c_test.hh"


#include <svdpi.h>

// tbench functions
extern "C" int sim_exit(int code);

I2cTest* I2cTest::i2c_interface = nullptr;



extern "C" void i2c_shadow_init(const svOpenArrayHandle ptr) {}

extern "C" void i2c_shadow_interface(const svOpenArrayHandle ptr) {
  const int* input_array = static_cast<const int*>(svGetArrayPtr(ptr));
  I2cTest::GetInstanse()->Interface(input_array);
}

extern "C" void i2c_shadow_eos(const svOpenArrayHandle ptr) {
  VLOG(0, "Info: End of Simulation!!\n");
  I2cTest::GetInstanse()->Counter();
}

I2cTest* I2cTest::GetInstanse() {
  if(i2c_interface == nullptr) {
    i2c_interface = new I2cTest();
  }
  return i2c_interface;
}

I2cTest::I2cTest() {
  i2c_shadow_model.reset(new I2cShadowModel);
}

void I2cTest::Interface(const int* input_array) {
  i2c_shadow_model->Interface(input_array);
}

void I2cTest::Counter() {
  i2c_shadow_model->Counter();
}





