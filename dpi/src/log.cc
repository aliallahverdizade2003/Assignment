#include "log.hh"

int logger::log_lvl = 0;

void logger::SetLogLvl(int lvl) {
  log_lvl = lvl;
}
