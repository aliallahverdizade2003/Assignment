#include "test_template.hh"
#include "log.hh"

#include <vector>
#include <iostream>
#include <svdpi.h>

// tbench functions
extern "C" void sim_exit(int code);
extern "C" void drive(const int*);

// Test Holder
extern void init_tests(int seed);
extern void clean_tests();

// will be filled by model test_handler init_tests function
std::vector<TestTemplate*> tests;

static int passed_tests = 0;
static int failed_tests = 0;
static int timeout_tests = 0;
static int tests_cntr = 0;
static int timeout_cntr = 0;
static int* output_array = nullptr;

// Test Interface
extern "C" void trick_box_init(int seed) {
  // clean tests vector
  tests.clear();
  init_tests(seed);
}

extern "C" void trick_box_interface(const svOpenArrayHandle ptr) {
  const int* input_array = static_cast<const int*>(svGetArrayPtr(ptr));

  if(tests_cntr < tests.size()) {
    auto ret = tests[tests_cntr]->Interface(input_array, &output_array);
    timeout_cntr++;
    if(ret == TestTemplate::state_t::PASSED) {
      tests_cntr++;
      passed_tests++;
      timeout_cntr = 0;
      VLOG(0, "Info: Test number %d has passed!\n", tests_cntr);
    } else if(ret == TestTemplate::state_t::FAILED) {
      failed_tests++;
      timeout_cntr = 0;
      VLOG(0, "Error: Test number %d has failed!\n", tests_cntr);
      if(tests[tests_cntr]->IsCritical()) {
        TestFailed;
        sim_exit(1);
      }
      tests_cntr++;
    } else if(timeout_cntr >= tests[tests_cntr]->GetTimeout()) {
      timeout_tests++;
      timeout_cntr = 0;
      VLOG(0, "Error: Test number %d has timeout!\n", tests_cntr);
      if(tests[tests_cntr]->IsCritical()) {
        TestFailed;
        sim_exit(1);
      }
      tests_cntr++;
    }
  } else {
    VLOG(0, "Info: Passed = %d, Failed = %d, Timeout = %d!\n", 
      passed_tests, failed_tests, timeout_tests);
    if(passed_tests < tests_cntr) {
      TestFailed;
      sim_exit(1);
    } else {
#ifndef USE_CPP_RANDOM_CLOCK
      TestPassed;
#endif
      sim_exit(0);
    }
  }
  drive(output_array);
}

extern "C" void trick_box_eos() {
  // clean tests
  clean_tests();
}
