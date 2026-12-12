#include <iostream>
#include <svdpi.h>

#include "log.hh"
#include "scrambler.hh"

#define DBG
#undef DBG

#define QUAD_COUNT 8

extern uint32_t Output_phase[QUAD_COUNT];
extern uint32_t Input_phase[QUAD_COUNT];
extern uint32_t SPI_clkDiv[QUAD_COUNT];
extern uint32_t Cs_Active_Level[QUAD_COUNT];
extern uint32_t Byte_num[QUAD_COUNT];
extern uint32_t SPI_clkInv[QUAD_COUNT];
extern uint32_t Mode[QUAD_COUNT];
extern uint32_t OE[QUAD_COUNT];

extern bool g_locked{false};

// tbench functions
extern "C" int sim_exit(int code);

#ifdef USE_CPP_RANDOM_CLOCK
static bool checker_failed{};
static bool checked_tx_word{};
#endif

static void report_checker_failure(int code) {
#ifdef USE_CPP_RANDOM_CLOCK
  checker_failed = true;
#else
  sim_exit(code);
#endif
}

int32_t bit_pos_tx{};
uint32_t rec_data_tx[4]{};
uint32_t data_arr_tx[4][21]{};
uint32_t wordAlignDataOut_tx[4][2]{};
uint32_t selectedIndex_tx[4]{};
bool waLock_tx[4]{};
uint32_t selectedData_tx[4]{};
uint32_t alignCount_array_tx[4][21]{};
uint32_t array_index_tx{};
uint32_t dataOut_tx[4]{};
uint32_t dataOut_i_tx[4]{};
uint32_t refBitArray_tx[4]{};
bool counterRst_tx[4]{};
uint32_t cnt_tx[4]{};
bool csLock_tx[4]{};
Scrambler scrambler_tx;

uint32_t seed_match_counter_0{};
uint32_t seed_match_counter_1{};
uint32_t seed_match_counter_2{};
uint32_t seed_match_counter_3{};

void SyncCounterTx(uint32_t l);
void WordAlignDetectTx(uint32_t l);
void DeScrambleTx(uint32_t l);

static uint32_t spi_counter_edge_400M[QUAD_COUNT]{};
static bool spi_x_on_the_fly[QUAD_COUNT]{};
static bool spi_x_first_time[QUAD_COUNT]{};
static bool spi_x_last_time[QUAD_COUNT]{};
static uint32_t spi_bit_counter[QUAD_COUNT]{};
static uint32_t spi_times_counter[QUAD_COUNT]{};
static bool sample_data[QUAD_COUNT]{};

void CheckTx() {
  const uint32_t _DATA = 0xdeadbeefUL;
  static uint32_t _counter_0[8][4];
  static uint32_t _temp_data_0[8][4];
  static bool _temp_data_matched_0[8][4];
  static bool _flag_0[8];
  static uint32_t _counter_1[8][2];
  static uint32_t _temp_data_1[8][2];
  static bool _temp_data_matched_1[8][2];
  static uint32_t _counter_2[8];
  static uint32_t _temp_data_2[8];
  static bool _temp_data_matched_2[8];

  static bool _first_time = true;
  if (_first_time) {
    _first_time = false;
    for (int i = 0; i < 8; i++) {
      for (int j = 0; j < 4; j++) {
        _counter_0[i][j] = 0UL;
        _temp_data_0[i][j] = _DATA;
        _temp_data_matched_0[i][j] = true;
      }
      for (int j = 0; j < 2; j++) {
        _counter_1[i][j] = 0UL;
        _temp_data_1[i][j] = _DATA;
        _temp_data_matched_1[i][j] = true;
      }
      _flag_0[i] = 0UL;
      _counter_2[i] = 0UL;
      _temp_data_2[i] = _DATA;
      _temp_data_matched_2[i] = true;
    }
  }


  if (waLock_tx[0] && csLock_tx[0]) {
    for (int i = 0; i < 8; i++) {
      if (Mode[i] == 0) {
        if (OE[i] == 0) {
          if (_flag_0[i]) {
            _flag_0[i] = false;
            _temp_data_0[i][0] <<= 1;
            _temp_data_0[i][0] |= ((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i));
            if (_temp_data_0[i][0] == _DATA) {
              _temp_data_matched_0[i][0] = true;
            }
            if (++_counter_0[i][0] > 64) {
              _counter_0[i][0] = 0;
              if (_temp_data_matched_0[i][0] == false) {
                printf("Checker Error: SEED is not found on line 0 of quad:%d!\n", i);
                TestFailed;
                report_checker_failure(1);
              } else {
                _temp_data_matched_0[i][0] = false;
                seed_match_counter_0++;
              }
            }
            _temp_data_0[i][1] <<= 1;
            _temp_data_0[i][1] |= ((dataOut_tx[0] & (2UL << (2 * i))) >> (2 * i + 1));
            if (_temp_data_0[i][1] == _DATA) {
              _temp_data_matched_0[i][1] = true;
            }
            if (++_counter_0[i][1] > 64) {
              _counter_0[i][1] = 0;
              if (_temp_data_matched_0[i][1] == false) {
                printf("Checker Error: SEED is not found on line 1 of quad:%d!\n", i);
                TestFailed;
                report_checker_failure(2);
              } else {
                _temp_data_matched_0[i][1] = false;
                seed_match_counter_0++;
              }
            }
          } else {
            _flag_0[i] = true;
            _temp_data_0[i][2] <<= 1;
            _temp_data_0[i][2] |= ((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i));
            if (_temp_data_0[i][2] == _DATA) {
              _temp_data_matched_0[i][2] = true;
            }
            if (++_counter_0[i][2] > 64) {
              _counter_0[i][2] = 0;
              if (_temp_data_matched_0[i][2] == false) {
                printf("Checker Error: SEED is not found on line 2 of quad:%d!\n", i);
                TestFailed;
                report_checker_failure(3);
              } else {
                _temp_data_matched_0[i][2] = false;
                seed_match_counter_0++;
              }
            }
            _temp_data_0[i][3] <<= 1;
            _temp_data_0[i][3] |= ((dataOut_tx[0] & (2UL << (2 * i))) >> (2 * i + 1));
            if (_temp_data_0[i][3] == _DATA) {
              _temp_data_matched_0[i][3] = true;
            }
            if (++_counter_0[i][3] > 64) {
              _counter_0[i][3] = 0;
              if (_temp_data_matched_0[i][3] == false) {
                printf("Checker Error: SEED is not found on line 3 of quad:%d!\n", i);
                TestFailed;
                report_checker_failure(4);
              } else {
                _temp_data_matched_0[i][3] = false;
                seed_match_counter_0++;
              }
            }
          }
        }
      } else if (Mode[i] == 1) {
        _temp_data_1[i][0] <<= 1;
        _temp_data_1[i][0] |= ((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i));
        if (_temp_data_1[i][0] == _DATA) {
          _temp_data_matched_1[i][0] = true;
        }
        if (++_counter_1[i][0] > 64) {
          _counter_1[i][0] = 0;
          if (_temp_data_matched_1[i][0] == false) {
            TestFailed;
            report_checker_failure(5);
          } else {
            _temp_data_matched_1[i][0] = false;
            seed_match_counter_1++;
          }
        }
        _temp_data_1[i][1] <<= 1;
        _temp_data_1[i][1] |= ((dataOut_tx[0] & (2UL << (2 * i))) >> (2 * i + 1));
        if (_temp_data_1[i][1] == _DATA) {
          _temp_data_matched_1[i][1] = true;
        }
        if (++_counter_1[i][1] > 64) {
          _counter_1[i][1] = 0;
          if (_temp_data_matched_1[i][1] == false) {
            TestFailed;
            report_checker_failure(6);
          } else {
            _temp_data_matched_1[i][1] = false;
            seed_match_counter_1++;
          }
        }
      } else if (Mode[i] == 2) {
        _temp_data_2[i] <<= 1;
        _temp_data_2[i] |= ((dataOut_tx[0] & (2UL << (2 * i))) >> (2 * i + 1));
        if (_temp_data_2[i] == _DATA) {
          _temp_data_matched_2[i] = true;
        }
        _temp_data_2[i] <<= 1;
        _temp_data_2[i] |= ((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i));
        if (_temp_data_2[i] == _DATA) {
          _temp_data_matched_2[i] = true;
        }
        _counter_2[i] += 2;
        if (_counter_2[i] > 64) {
          _counter_2[i] = 0;
          if (_temp_data_matched_2[i] == false) {
            TestFailed;
            report_checker_failure(7);
          } else {
            _temp_data_matched_2[i] = false;
            seed_match_counter_2++;
          }
        }
      } else {
        static uint32_t _buffer[8] = {0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0UL};
        static uint32_t _counter[8] = {0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0UL};
        static bool _first_x[8] = {true, true, true, true, true, true, true, true};
        static bool _flag_start_x[8] = {true, true, true, true, true, true, true, true};
        bool _mid_match = false;
        if (spi_x_on_the_fly[i] == false) {
          if (((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i)) == 0x1UL) {
            _flag_start_x[i] = false;
          }
          if ((_flag_start_x[i] == false) && (((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i)) == 0x0UL)) {
            _flag_start_x[i] = true;
            spi_x_on_the_fly[i] = true;
            spi_x_first_time[i] = true;
            spi_x_last_time[i] = false;
            spi_counter_edge_400M[i] = 0UL;
            spi_times_counter[i] = 0UL;
            //printf("Checker Info: received start bits on %d\n", i);
          }
        }
        if (SPI_clkDiv[i] == 1) {
          if (spi_x_on_the_fly[i]) {
            //printf("Checker Info: received data %x on %d\n", ((dataOut_tx[0] & (3UL << (2 * i))) >> (2 * i)), i);
            if (spi_x_first_time[i]) {
              spi_x_first_time[i] = false;
            } else {
              _counter[i]++;
              _buffer[i] <<= 1;
              _buffer[i] |= ((dataOut_tx[0] & (2UL << (2 * i))) >> (2 * i + 1));
              if (0xdeadbeefUL == _buffer[i]) {
                _mid_match = true;
              }
            //}
            //if (spi_x_last_time[i]) {
            //  spi_x_last_time[i] = false;
            //} else {
              _counter[i]++;
              _buffer[i] <<= 1;
              _buffer[i] |= ((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i));
            }
          }
        } else if (SPI_clkDiv[i] == 2) {
          if (spi_x_on_the_fly[i] && sample_data[i]) {
            _counter[i]++;
            sample_data[i] = false;
            _buffer[i] <<= 1;
            _buffer[i] |= ((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i));
          }
        } else {
          if (spi_x_on_the_fly[i] && sample_data[i]) {
            if (spi_x_first_time[i]) {
              spi_x_first_time[i] = false;
            } else {
              _counter[i]++;
              sample_data[i] = false;
              _buffer[i] <<= 1;
              _buffer[i] |= ((dataOut_tx[0] & (1UL << (2 * i))) >> (2 * i));
            }
          }
        }
        if (spi_x_on_the_fly[i]) {
          //printf("quad:%d buffer is 0x%x\n", i, _buffer[i]);
          if (_mid_match || (0xdeadbeefUL == _buffer[i])) {
            //printf("Checker Info: buffer matches SEED at cnt %d on SPI q %d!\n", _counter[i], i);
            _counter[i] = 0UL;
            _first_x[i] = false;
            seed_match_counter_3++;
          } else if (_first_x[i]) {
            if (_counter[i] == 64UL) {
              printf("Checker Error: SEED is not found on SPI quad:%d!\n", i);
              TestFailed;
              report_checker_failure(8);
            }
          } else {
            if (_counter[i] == 32UL) {
              printf("Checker Error: SEED is not found on SPI quad:%d!\n", i);
              TestFailed;
              report_checker_failure(9);
            }
          }
        }
      }
    }
  }
}

extern "C" void checker_400M_interface() {
    static bool first_time = true;
    if (first_time) {
        first_time = false;
        for (int k = 0; k < QUAD_COUNT; k++) {
            spi_counter_edge_400M[k] = 0UL;
            spi_x_on_the_fly[k] = false;
            spi_x_first_time[k] = true;
            spi_x_last_time[k] = false;
            spi_bit_counter[k] = 0UL;
            spi_times_counter[k] = 0UL;
            sample_data[k] = false;
        }
    }
    for (int k = 0; k < QUAD_COUNT; k++) {
        if (Mode[k] == 3) {
            if (spi_x_on_the_fly[k]) {
                if ((spi_counter_edge_400M[k]++ % (SPI_clkDiv[k] * 4)) == 0) {
                    if (spi_bit_counter[k]++ == (Byte_num[k] * 8)) {
                        spi_x_on_the_fly[k] = false;
                        spi_bit_counter[k] = 0UL;
                    } else {
                        if (spi_bit_counter[k] == (Byte_num[k] * 8 - 1)) {
                            spi_x_last_time[k] = true;
                        }
                    }
                } else {
                  if ((spi_counter_edge_400M[k] % (SPI_clkDiv[k] * 4)) == (SPI_clkDiv[k] * 4 - 1)) {
                    sample_data[k] = true;
                  }
                }
            }
        }
    }
}

extern "C" void checker_eos() {
#ifdef USE_CPP_RANDOM_CLOCK
  if (!checked_tx_word) {
    printf("Checker Error: no TX word was decoded with word and counter lock.\n");
    checker_failed = true;
  }
  if (checker_failed) {
    sim_exit(1);
  }
#endif
  printf("Seed-Match Counter M0: %d\n", seed_match_counter_0);
  printf("Seed-Match Counter M1: %d\n", seed_match_counter_1);
  printf("Seed-Match Counter M2: %d\n", seed_match_counter_2);
  printf("Seed-Match Counter M3: %d\n", seed_match_counter_3);
}

extern "C" void checker_pos_interface(const int signals) {
  uint8_t stream_line[4];
  stream_line[0] = (signals & 0x1UL) >> 0;

  for (int l = 0; l < 1; l++) {
    rec_data_tx[l] |= (stream_line[l]? (1UL << (19 - bit_pos_tx)) : 0UL);
  }

  if (++bit_pos_tx > 19) {
    for (uint32_t l = 0; l < 1; l++) {
      wordAlignDataOut_tx[l][1] = wordAlignDataOut_tx[l][0];
      wordAlignDataOut_tx[l][0] = rec_data_tx[l];
      rec_data_tx[l] = 0;
      bit_pos_tx = 0;

      SyncCounterTx(l);
      WordAlignDetectTx(l);
      DeScrambleTx(l);
    }

    g_locked = waLock_tx[0] && csLock_tx[0];

#ifdef USE_CPP_RANDOM_CLOCK
    if (g_locked) checked_tx_word = true;
#endif
    if (g_locked) CheckTx();
  }
}

extern "C" void checker_neg_interface(const int signals) {
  uint8_t stream_line[4];
  stream_line[0] = (signals & 0x1UL) >> 0;

  for (int l = 0; l < 1; l++) {
    rec_data_tx[l] |= (stream_line[l]? (1UL << (19 - bit_pos_tx)) : 0UL);
  }

  bit_pos_tx++;
}

void SyncCounterTx(uint32_t l) {
  if(cnt_tx[l] == (63-3)) {
    if(counterRst_tx[l]) {
      csLock_tx[l] = true;
    } else {
      csLock_tx[l] = false;
    }
  }

  if(counterRst_tx[l]) {
    cnt_tx[l] = 63-2;
  } else {
    cnt_tx[l]++;
    // 7bit cnt_tx
    if(cnt_tx[l] == (1<<7)) {
      cnt_tx[l] = 0;
    }
  }

  if(!waLock_tx[l]) {
    csLock_tx[l] = false;
  } else {

  }

  counterRst_tx[l] = false;
  if((refBitArray_tx[l] & 0x3F) == 0x38) {
    counterRst_tx[l] = true;
  }

  refBitArray_tx[l] = (refBitArray_tx[l] >> 1) | ((selectedData_tx[l] & (1 << 10)) >> 5);
}

void WordAlignDetectTx(uint32_t l) {
  uint32_t mask1 = (1<<20)-1;
  uint32_t mask2 = 0;
  for(int i = 0; i < 21; i++) {
    data_arr_tx[l][i] = ((wordAlignDataOut_tx[l][0] & mask1) >> i)
      | ((wordAlignDataOut_tx[l][1] & mask2) << (20 - i));
    mask1 -= (1<<i);
    mask2 += (1<<i);
  }

  if(waLock_tx[l]) {
    selectedData_tx[l] = data_arr_tx[l][selectedIndex_tx[l]];
  } else {
    selectedData_tx[l] = 0;
  }

  waLock_tx[l] = false;

  for(int i = 0; i < 21; i++) {
    if(alignCount_array_tx[l][i] == 30) {
      selectedIndex_tx[l] = i;
      waLock_tx[l] = true;
      break;
    }
  }

  for(int i = 0; i < 21; i++) {
    if((data_arr_tx[l][i] & (1 << 19)) && !(data_arr_tx[l][i] & 1)) {
      if(alignCount_array_tx[l][i] < 30) {
        alignCount_array_tx[l][i]++;
      }
    } else {
      alignCount_array_tx[l][i] = 0;
    }
  }
}

void DeScrambleTx(uint32_t l) {
  dataOut_i_tx[l] = scrambler_tx.Decode(selectedData_tx[l], cnt_tx[l]);
  dataOut_tx[l] = ((dataOut_i_tx[l] & 0xFF) << 8) | ((dataOut_i_tx[l] & 0xFF00) >> 8);
  if (waLock_tx[l] && csLock_tx[l]) {
    //printf("data[%d] = 0x%x\n", l, dataOut_tx[l]);
  }
}
