#ifndef I2C_TEST_HH
#define I2C_TEST_HH

#include "i2c_shadow_model.hh"

#include <memory>

class I2cTest {
  public:
    static I2cTest* GetInstanse();

    void Interface(const int* input_array);
    void Counter();

  private:
    explicit I2cTest();

  private:
    static I2cTest* i2c_interface;
    std::unique_ptr<I2cShadowModel> i2c_shadow_model;
};

#endif // I2C_TEST_HH
