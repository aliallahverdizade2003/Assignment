#include "test_template.hh"
#include "test_counter.hh"

#include <vector>

extern std::vector<TestTemplate*> tests;

void init_tests(int seed) {
  tests.push_back(reinterpret_cast<TestTemplate*>(new TestCounter));
}

void clean_tests() {
  for(int i = 0; i < tests.size(); i++) {
    delete tests[i];
  }
}
