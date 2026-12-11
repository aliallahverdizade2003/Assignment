#ifndef LOG_HH
#define LOG_HH

#include <iostream>

class logger {
  public:
    // no instance
    logger() = delete;
    ~logger() = delete;

    static void SetLogLvl(int lvl);

  public:
    static int log_lvl;
};

#define VLOG(lvl, expr ...) \
  if(logger::log_lvl >= lvl) \
    printf(expr);

#define LOG(expr ...) \
  printf(expr);

#define TestPassed \
  VLOG(0, "** TEST PASSED **\n")

#define TestFailed \
  VLOG(0, "** TEST FAILED **\n")


#endif // LOG_HH
