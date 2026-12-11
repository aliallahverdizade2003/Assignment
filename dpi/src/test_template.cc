#include "test_template.hh"

TestTemplate::TestTemplate() {}

TestTemplate::~TestTemplate() {}

void TestTemplate::SetTimeout(int timeout) {
  this->test_timeout = timeout;
}

void TestTemplate::SetCritical() {
  this->is_critical = true;
}

int TestTemplate::GetTimeout() {
  return test_timeout;
}

bool TestTemplate::IsCritical() {
  return is_critical;
}
