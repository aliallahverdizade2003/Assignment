#ifndef TEST_TEMPLATE_HH
#define TEST_TEMPLATE_HH

#include <cstdint>

class TestTemplate {
  public:
    enum class state_t {
      PASSED = 0,
      FAILED,
      RUNNING
    };

  public:
    explicit TestTemplate();
    virtual ~TestTemplate();

    // necessary virtual functions
    virtual state_t Interface(const int* input_array, int** output_array) = 0;

    void SetTimeout(int timeout);
    void SetCritical();

    int GetTimeout();
    bool IsCritical();

  private:
    int test_timeout{};
    bool is_critical{};
};

#endif // TEST_TEMPLATE_HH
