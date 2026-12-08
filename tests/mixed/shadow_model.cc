#include <iostream>
#include <deque>
#include <svdpi.h>

#include "log.hh"
#include "scrambler.hh"

#define DBG
#undef DBG

#define QUAD_COUNT 8

extern uint32_t Cs_Activated_Delay[QUAD_COUNT];
extern uint32_t Output_phase[QUAD_COUNT];
extern uint32_t Input_phase[QUAD_COUNT];
extern uint32_t SPI_clkDiv[QUAD_COUNT];
extern uint32_t Cs_Active_Level[QUAD_COUNT];
extern uint32_t Reserved[QUAD_COUNT];
extern uint32_t Byte_num[QUAD_COUNT];
extern uint32_t SPI_clkInv[QUAD_COUNT];
extern uint32_t Mode[QUAD_COUNT];
extern uint32_t OE[QUAD_COUNT];

unsigned int _test_fail = 0UL;

// tbench functions
#if 1
extern "C" int sim_exit(int code);
#else
static int sim_exit(int code) {
  return 0;
}
#endif
extern "C" int check_tx(int tx);
extern "C" int drive_debug1(int sig1, int sig2, int sig3, int sig4);
extern "C" int drive_debug2(int sig1, int sig2, int sig3, int sig4);
extern "C" int drive_debug3(int sig1);
extern "C" int drive_quads_debug(int quads_o, int quads_oen);

unsigned int _debug1 = 0UL;
unsigned int _debug2 = 0UL;
unsigned int _debug3 = 0UL;
unsigned int _debug4 = 0UL;
unsigned int _debug5 = 0UL;
unsigned int _debug6 = 0UL;
unsigned int _debug7 = 0UL;
unsigned int _debug8 = 0UL;
bool _lock = false;
bool _lock_p1 = false;
bool _lock_p2 = false;
bool _lock_p3 = false;
bool __lock_p3 = false;
bool _lock_p4 = false;
bool _lock_p5 = false;
bool _lock_p6 = false;
bool _lock_p7 = false;
bool __lock_p7 = false;
bool _lock_p8 = false;
bool _lock_p9 = false;
bool __lock_p9 = false;
bool _lock_p10 = false;
bool _lock_p11 = false;
bool _lock_p12 = false;
bool _lock_p13 = false;
bool _lock_p14 = false;
bool _lock_p15 = false;
bool __lock_p15 = false;
int32_t bit_pos{};
int32_t tx_bit_pos{};
uint32_t rec_data[4]{};
uint32_t data_arr[4][21]{};
uint32_t wordAlignDataOut[4][2]{};
uint32_t selectedIndex[4]{};
bool waLock[4]{};
uint32_t selectedData[4]{};
uint32_t alignCount_array[4][21]{};
uint32_t array_index{};
uint32_t txDataBuffered{};
static bool tx_midpoint_enabled{};
static bool tx_frame_started{};
static bool tx_word_available{};
static std::deque<uint32_t> tx_expected_words;
uint32_t txData[4]{};
uint32_t dataOut[4]{};
uint32_t dataOut_i[4]{};
uint32_t refBitArray[4]{};
bool counterRst[4]{};
uint32_t cnt[4]{};
bool csLock[4]{};
uint32_t quadsDataIn{};
uint32_t quadsDataIn_p1{};
uint32_t quadsDataIn_p2{};
uint32_t quadsDataIn_16x{0};
uint32_t quadsDataOut{};
uint32_t quadsDataOut_p1{};
uint32_t quadsDataOut_p2{};
uint32_t quadsDataOut_p3{};
uint32_t quadsDataOut_p4{0};
uint32_t quadsDataOut_p5{0};
uint32_t quadsDataOut_p6{0};
uint32_t quadsDataOut_p7{0};
uint32_t quadsDataOut_16x{0};
uint32_t spiDesRawDataBit[8]{0, 0, 0, 0, 0, 0, 0, 0};
uint32_t spiDesSdoIsHighZ[8]{0, 0, 0, 0, 0, 0, 0, 0};
uint32_t spiDesRawDataBit_p1[8]{0, 0, 0, 0, 0, 0, 0, 0};
uint32_t spiSerRawDataBit[8]{0, 0, 0, 0, 0, 0, 0, 0};
uint32_t spiSerDataInputBit[8]{0, 0, 0, 0, 0, 0, 0, 0};
uint32_t quadsDataOutEn{};
uint64_t check_quads_counter[4]{0UL, 0UL, 0UL, 0UL};
uint64_t check_lvds_counter{0UL};
Scrambler scrambler;

void SyncCounter(uint32_t l);
void WordAlignDetect(uint32_t l);
void DeScramble(uint32_t l);

uint32_t bit_reverse(const uint32_t bits, const uint8_t bit_count) {
  uint32_t res = 0;
  for (int i = 0; i < bit_count; i++) {
    if (bits & (1UL << i)) {
      res |= (1UL << (bit_count - 1 - i));
    }
  }
  return res;
}

uint8_t Scrambler(const uint8_t counter);

uint32_t permute(uint16_t d, uint16_t negate, uint16_t cnt);

uint8_t ref_bit(uint8_t cnt);

int disparity(uint32_t input, uint32_t n_bits) {
  int ans = 0;
  for(uint32_t i = 0; i < n_bits; i++) {
    if(input & (1 << i)) {
      ans--;
    } else {
      ans++;
    }
  }
  return ans;
}

static int32_t spi_ser_phase_counter[QUAD_COUNT]{0, 0, 0, 0, 0, 0, 0, 0};
static uint32_t spi_ser_bit_counter[QUAD_COUNT]{0, 0, 0, 0, 0, 0, 0, 0};
static uint32_t spi_ser_state[QUAD_COUNT]{0, 0, 0, 0, 0, 0, 0, 0};

static int32_t spi_des_phase_counter[QUAD_COUNT]{0, 0, 0, 0, 0, 0, 0, 0};
static uint32_t spi_des_bit_counter[QUAD_COUNT]{0, 0, 0, 0, 0, 0, 0, 0};
static uint32_t spi_des_sck_counter[QUAD_COUNT]{0, 0, 0, 0, 0, 0, 0, 0};
static uint32_t spi_des_state[QUAD_COUNT]{0, 0, 0, 0, 0, 0, 0, 0};
static uint32_t spi_des_sdo_x[8]{0, 0, 0, 0, 0, 0, 0, 0};

void ComputeTxData() {
  static bool first_time = true;
  static uint8_t local_counter = 0;
  static uint16_t reversed_first_half_r1 = 0;
  static int first_newWordDisp = 0;
  static uint32_t first_dataOut_r1 = 0;
  static uint32_t first_dataOut_neg_r1 = 0;
  static uint32_t first_rateAdapterdataIn = 0;
  static uint32_t first_rateAdapterdataIn_r1 = 0;
  static uint32_t first_rateAdapterdataIn_r2 = 0;
  static int first_dispAcc = 0;

  _debug3 = local_counter;

  //const uint16_t first_half = 0xffffUL & dataOut[0]; // Loop back
  const uint16_t first_half = 0xffffUL & quadsDataIn_p2;
  const uint16_t reversed_first_half = bit_reverse(first_half, 16);
  uint8_t rndOut = Scrambler(local_counter);
  const uint16_t scrambled_registered_reversed_first_half = ((((reversed_first_half_r1 & 0xff00U) >> 8) ^ (uint16_t)rndOut) << 8) | ((reversed_first_half_r1 & 0xffU) ^ (uint16_t)rndOut);
  const uint16_t rev_scrambled_registered_reversed_first_half = bit_reverse(scrambled_registered_reversed_first_half, 16);
  const uint32_t first_permute_neg = permute(rev_scrambled_registered_reversed_first_half, 1, (local_counter & 0x1e) >> 1);
  const uint32_t first_permute_pos = permute(rev_scrambled_registered_reversed_first_half, 0, (local_counter & 0x1e) >> 1);
  const uint8_t refBit = ref_bit(local_counter);
  uint32_t rev_first_permute_neg = bit_reverse(first_permute_neg, 17);
  uint32_t rev_first_permute_pos = bit_reverse(first_permute_pos, 17);
  uint32_t first_dataOut = 0;
  uint32_t first_dataOut_neg = 0;
  first_dataOut |= (0UL << 0);
  first_dataOut |= ((rev_first_permute_pos & 0x1ffU) << 1);
  first_dataOut |= (refBit << 10);
  first_dataOut |= (((rev_first_permute_pos & 0x1fe00U) >> 9) << 11);
  first_dataOut |= (1UL << 19);
  first_dataOut_neg |= (0UL << 0);
  first_dataOut_neg |= ((rev_first_permute_neg & 0x1ffU) << 1);
  first_dataOut_neg |= (refBit << 10);
  first_dataOut_neg |= (((rev_first_permute_neg & 0x1fe00U) >> 9) << 11);
  first_dataOut_neg |= (1UL << 19);
  txData[0] = first_rateAdapterdataIn_r2;
  // Idle words are zero. Queue every encoded word, including repeated data.
  if(tx_midpoint_enabled && (txData[0] & (1U << 19))) {
    tx_expected_words.push_back(txData[0]);
  }
  first_rateAdapterdataIn_r2 = first_rateAdapterdataIn_r1;
  first_rateAdapterdataIn_r1 = first_rateAdapterdataIn;
  bool same_sign = ((first_newWordDisp >= 0) && (first_dispAcc >= 0)) || ((first_newWordDisp < 0) && (first_dispAcc < 0));
  if (first_time) {
    first_time = false;
  } else {
    if (same_sign) {
      first_rateAdapterdataIn = first_dataOut_neg_r1;
      first_dispAcc = first_dispAcc + disparity(first_dataOut_neg_r1, 20);
    } else {
      first_rateAdapterdataIn = first_dataOut_r1;
      first_dispAcc = first_dispAcc + disparity(first_dataOut_r1, 20);
    }
  }
  if (++local_counter == 128) {
    local_counter = 0;
  }
  first_newWordDisp = disparity(first_dataOut, 20);
  first_dataOut_r1 = first_dataOut;
  first_dataOut_neg_r1 = first_dataOut_neg;
  reversed_first_half_r1 = reversed_first_half;
}

extern "C" void shadow_model_eos() {
  if(_test_fail == 1) {
    sim_exit(1);
  } else {
    if (check_lvds_counter < 1000) {
      printf("Shadow Model Error: lvds was not checked enough\n");
      sim_exit(1);
      TestFailed;
    }
  }
  printf("\nShadow Model LVDS Check Counter: %ld\n", check_lvds_counter);
  printf("Shadow Model Mode 0 Quads Check Counter: %ld\n", check_quads_counter[0]);
  printf("Shadow Model Mode 1 Quads Check Counter: %ld\n", check_quads_counter[1]);
  printf("Shadow Model Mode 2 Quads Check Counter: %ld\n", check_quads_counter[2]);
  printf("Shadow Model Mode 3 Quads Check Counter: %ld\n\n", check_quads_counter[3]);
}

extern "C" void shadow_model_init(const svOpenArrayHandle ptr) {
}

static uint32_t counter_edge_400M{0UL};
static uint32_t counter_edge_400M_in_temp{0UL};
static uint32_t counter_edge_400M_out_temp{0UL};
static uint32_t counter_edge_400M_in_phase{0UL};
static uint32_t counter_edge_400M_out_phase{0UL};

static uint32_t _quadsDataOutEn_p1 = 0x0UL;
static uint32_t _quadsDataOutEn_p2 = 0x0UL;
static uint32_t _quadsDataOutEn_p3 = 0x0UL;
static uint32_t _quadsDataOutEn_p4 = 0x0UL;
static uint32_t _quadsDataOut_p1 = 0x0UL;
static uint32_t _quadsDataOut_p2 = 0x0UL;
static uint32_t _quadsDataOut_p3 = 0x0UL;
static uint32_t _quadsDataOut_p4 = 0x0UL;

static uint32_t reverse_bits(uint32_t value, uint32_t nbits) {
    uint32_t result = 0;

    for (uint32_t i = 0; i < nbits; ++i) {
        result <<= 1;
        result |= (value >> i) & 1U;
    }

    return result;
}

void senseQuads(const int signals, const int spi_signals) {
  static bool first_time = true;
  static bool cs_is_activated[16][8];

  if (first_time) {
      first_time = false;
      for (int j = 0; j < 16; j++) {
          for (int k = 0; k < QUAD_COUNT; k++) {
              cs_is_activated[j][k] = false;
          }
      }
  }

  for (int k = 0; k < QUAD_COUNT; k++) {
    if (Mode[k] == 0) {
      if ((counter_edge_400M_in_phase % 16) == Input_phase[k]) {
        quadsDataIn_16x &= ~(0xfUL << (k * 4));
        quadsDataIn_16x |= (signals & (0xfUL << (k * 4)));
      }
    } else if (Mode[k] == 1) {
      if ((counter_edge_400M_in_phase % 8) == Input_phase[k]) {
        quadsDataIn &= ~(0x3UL << (k * 2));
        quadsDataIn |= (((signals & (0x3UL << (k * 4))) >> (k * 4)) << (k * 2));
      }
    } else if (Mode[k] == 2) {
      if ((counter_edge_400M_in_phase % 4) == Input_phase[k]) {
        if ((counter_edge_400M_in_phase % 8) < 4) {
          quadsDataIn &= ~(0x1UL << (k * 2 + 1));
          quadsDataIn |= (((signals & (0x1UL << (k * 4))) >> (k * 4)) << (k * 2 + 1));
        } else {
          quadsDataIn &= ~(0x1UL << (k * 2));
          quadsDataIn |= (((signals & (0x1UL << (k * 4))) >> (k * 4)) << (k * 2));
        }
      }
    } else {
      static bool first_spi_time[8] = {true, true, true, true, true, true, true, true};
      static int32_t Input_phase_corrected[8];
      if (first_spi_time[k]) {
        int32_t _signed_input_phase = (Input_phase[k] >> 9)? -((1L << 10) - Input_phase[k]) : (int32_t)Input_phase[k];
        int32_t _temp = _signed_input_phase + 2 * (int32_t)SPI_clkDiv[k];
        if (_temp >= (2 * (int32_t)SPI_clkDiv[k])) {
          Input_phase_corrected[k] = _temp - 4 * (int32_t)SPI_clkDiv[k];
        } else {
          Input_phase_corrected[k] = _temp;
        }
      }

      for (int j = 15; j > 0; j--) {
        cs_is_activated[j][k] = cs_is_activated[j-1][k];
      }
      cs_is_activated[0][k] = ((_quadsDataOut_p3 & (0x2UL << (k * 4))) == (Cs_Active_Level[k] << (k * 4 + 1))) && ((_quadsDataOut_p4 & (0x2UL << (k * 4))) != (Cs_Active_Level[k] << (k * 4 + 1)));

      if (spi_ser_state[k] == 0) {
        spiSerRawDataBit[k] = 1;
        if (cs_is_activated[Cs_Activated_Delay[k]][k]) {
          spi_ser_phase_counter[k] = -2 * SPI_clkDiv[k];
          spi_ser_bit_counter[k] = 504;
          spi_ser_state[k] = 1;
        }
      } else if (spi_ser_state[k] == 1) {
        if (spi_ser_phase_counter[k] == (2 * SPI_clkDiv[k] - 1)) {
          spi_ser_phase_counter[k] = -2 * SPI_clkDiv[k];
          spiSerRawDataBit[k] = 0;
          spi_ser_state[k] = 2;
          spi_ser_bit_counter[k] = 0;
        } else {
          spi_ser_phase_counter[k]++;
        }
      } else {
        if (spi_ser_phase_counter[k] == Input_phase_corrected[k]) {
          spiSerDataInputBit[k] = (spi_signals & (0x1UL << (k * 4))) >> (k * 4);
        }
        if (spi_ser_phase_counter[k] == (2 * SPI_clkDiv[k] - 1)) {
          spi_ser_phase_counter[k] = -2 * SPI_clkDiv[k];
          spiSerRawDataBit[k] = spiSerDataInputBit[k];
          if (spi_ser_bit_counter[k] >= (Byte_num[k] * 8)) {
            spi_ser_state[k] = 0;
          } else {
            spi_ser_bit_counter[k]++;
          }
        } else {
          spi_ser_phase_counter[k]++;
        }
      }

      if ((counter_edge_400M_in_phase % 8) < 4) {
        quadsDataIn &= ~(0x1UL << (k * 2 + 1));
        quadsDataIn |= (spiSerRawDataBit[k] << (k * 2 + 1));
      } else {
        quadsDataIn &= ~(0x1UL << (k * 2));
        quadsDataIn |= (spiSerRawDataBit[k] << (k * 2));
      }
    }
  }

  drive_debug3(reverse_bits(quadsDataIn, 32));
}

void driveQuads() {
    static bool first_time = true;
    static uint32_t _quadsDataOut = 0x0UL;
    if (first_time) {
        first_time = false;
        for (int k = 0; k < QUAD_COUNT; k++) {
        }
    }
    for (int k = 0; k < QUAD_COUNT; k++) {
        if (Mode[k] == 0) {
            quadsDataOutEn &= ~(0xfUL << (k * 4));
            if (OE[k] == 1) {
                quadsDataOutEn |= (0xfUL << (k * 4));
            }
            if ((counter_edge_400M_out_phase % 16) == Output_phase[k]) {
                _quadsDataOut &= ~(0xfUL << (k * 4));
                _quadsDataOut |= (quadsDataOut_16x & (0xfUL << (k * 4)));
            }
        } else if (Mode[k] == 1) {
            quadsDataOutEn &= ~(0xfUL << (k * 4));
            quadsDataOutEn |= (0xcUL << (k * 4));
            if ((counter_edge_400M_out_phase % 8) == Output_phase[k]) {
                _quadsDataOut &= ~(0xcUL << (k * 4));
#ifdef POST_LAYOUT
                _quadsDataOut |= (((quadsDataOut_p7 & (0x3UL << (k * 2))) >> (k * 2)) << (k * 4 + 2));
#else
                _quadsDataOut |= (((quadsDataOut_p6 & (0x3UL << (k * 2))) >> (k * 2)) << (k * 4 + 2));
#endif
            }
        } else if (Mode[k] == 2) {
            quadsDataOutEn &= ~(0xfUL << (k * 4));
            quadsDataOutEn |= (0x4UL << (k * 4));
            if ((counter_edge_400M_out_phase % 4) == Output_phase[k]) {
                if ((counter_edge_400M_out_phase % 8) < 4) {
                    _quadsDataOut &= ~(0x4UL << (k * 4));
#ifdef POST_LAYOUT
                    _quadsDataOut |= (((quadsDataOut_p7 & (0x2UL << (k * 2))) >> (k * 2 + 1)) << (k * 4 + 2));
#else
                    _quadsDataOut |= (((quadsDataOut_p6 & (0x2UL << (k * 2))) >> (k * 2 + 1)) << (k * 4 + 2));
#endif
                } else {
                    _quadsDataOut &= ~(0x4UL << (k * 4));
#ifdef POST_LAYOUT
                    _quadsDataOut |= (((quadsDataOut_p7 & (0x1UL << (k * 2))) >> (k * 2)) << (k * 4 + 2));
#else
                    _quadsDataOut |= (((quadsDataOut_p6 & (0x1UL << (k * 2))) >> (k * 2)) << (k * 4 + 2));
#endif
                }
            }
        } else {
            static int32_t Signed_Output_phase[8];
            static bool first_spi_time[8] = {true, true, true, true, true, true, true, true};
            if (first_spi_time[k]) {
              first_spi_time[k] = false;
              Signed_Output_phase[k] = (Output_phase[k] >> 9)? -((1L << 10) - (int)Output_phase[k]) : (int)Output_phase[k];
              uint32_t _temp = (Cs_Active_Level[k])? 0UL : 1UL;
              _quadsDataOut &= ~(0x2UL << (k * 4)); // CS
              _quadsDataOut |= _temp << (k * 4 + 1);
            }
            quadsDataOutEn &= ~(0xfUL << (k * 4));
            quadsDataOutEn |= (0xeUL << (k * 4));
            if (spi_des_state[k] == 0) {
              if ((spiDesRawDataBit[k] == 0) && (spiDesRawDataBit_p1[k] == 1)) {
                spi_des_phase_counter[k] = -2 * SPI_clkDiv[k];
                spi_des_sck_counter[k] = 0;
                spi_des_bit_counter[k] = 0;
                spi_des_state[k] = 1;
                _quadsDataOut &= ~(0x8UL << (k * 4)); // SCK
                spi_des_sdo_x[k] = 0;
                _quadsDataOut &= ~(0x4UL << (k * 4)); // SDO
              }
            } else if (spi_des_state[k] == 1) {
              if (spi_des_sck_counter[k] == 2) {
                _quadsDataOut &= ~(0x2UL << (k * 4)); // CS
                _quadsDataOut |= Cs_Active_Level[k] << (k * 4 + 1);
#ifdef POST_LAYOUT
                spiDesSdoIsHighZ[k] = 0U;
#endif
              }
              if (spi_des_sck_counter[k] == 3) {
                spi_des_sdo_x[k] = spiDesRawDataBit[k];
                spi_des_sck_counter[k] = 4 * SPI_clkDiv[k] - 1;
                spi_des_state[k] = 2;
              } else {
                spi_des_sck_counter[k]++;
              }
            } else {
              if (spi_des_bit_counter[k] <= (Byte_num[k] * 8)) {
                if (spi_des_phase_counter[k] == Signed_Output_phase[k]) {
                  _quadsDataOut &= ~(0x4UL << (k * 4)); // SDO
                  _quadsDataOut |= spi_des_sdo_x[k] << (k * 4 + 2);
                }
              }
              if (spi_des_phase_counter[k] == (int32_t)(2 * SPI_clkDiv[k] - 1)) {
                spi_des_sdo_x[k] = spiDesRawDataBit[k];
                if (spi_des_bit_counter[k] > (Byte_num[k] * 8)) {
#ifdef POST_LAYOUT
                  spiDesSdoIsHighZ[k] = 1U;
#endif
                  _quadsDataOut &= ~(0x4UL << (k * 4)); // High-Z SDO
                  spi_des_state[k] = 0;
                  uint32_t _temp = (Cs_Active_Level[k])? 0UL : 1UL;
                  _quadsDataOut &= ~(0x2UL << (k * 4)); // CS
                  _quadsDataOut |= _temp << (k * 4 + 1);
                }
              }
              if (spi_des_sck_counter[k] == (2 * SPI_clkDiv[k] - 1)) {
                if (spi_des_bit_counter[k] < (Byte_num[k] * 8)) {
                  _quadsDataOut &= ~(0x8UL << (k * 4)); // SCK
                  _quadsDataOut |= (0x8UL << (k * 4));
                }
                spi_des_bit_counter[k]++;
              }
              if (spi_des_sck_counter[k] < (4 * SPI_clkDiv[k] - 1)) {
                spi_des_sck_counter[k]++;
              } else {
                spi_des_sck_counter[k] = 0;
                _quadsDataOut &= ~(0x8UL << (k * 4)); // SCK
              }
              if (spi_des_phase_counter[k] < (int32_t)(2 * SPI_clkDiv[k] - 1)) {
                spi_des_phase_counter[k]++;
              } else {
                spi_des_phase_counter[k] = -2 * SPI_clkDiv[k];
              }
            }
            spiDesRawDataBit_p1[k] = spiDesRawDataBit[k];
            if ((counter_edge_400M_out_phase % 8) == 0) {
#ifdef POST_LAYOUT
              spiDesRawDataBit[k] = ((quadsDataOut_p7 & (0x1UL << (2 * k + 1))) >> (2 * k + 1));
#else
              spiDesRawDataBit[k] = ((quadsDataOut_p6 & (0x1UL << (2 * k + 1))) >> (2 * k + 1));
#endif
            } else if ((counter_edge_400M_out_phase % 8) == 4) {
#ifdef POST_LAYOUT
              spiDesRawDataBit[k] = ((quadsDataOut_p7 & (0x1UL << (2 * k))) >> (2 * k));
#else
              spiDesRawDataBit[k] = ((quadsDataOut_p6 & (0x1UL << (2 * k))) >> (2 * k));
#endif
            }
        }
    }
    drive_quads_debug(_quadsDataOut_p1, _quadsDataOutEn_p1);
    _quadsDataOut_p4 = _quadsDataOut_p3;
    _quadsDataOut_p3 = _quadsDataOut_p2;
    _quadsDataOut_p2 = _quadsDataOut_p1;
    _quadsDataOut_p1 = _quadsDataOut;
    _quadsDataOutEn_p4 = _quadsDataOutEn_p3;
    _quadsDataOutEn_p3 = _quadsDataOutEn_p2;
    _quadsDataOutEn_p2 = _quadsDataOutEn_p1;
    _quadsDataOutEn_p1 = quadsDataOutEn;
}

void check_quads(uint32_t quads) {
  uint32_t _quadsDataOut_check = 0;
  uint32_t _quadsDataOutEn_check = 0;

  for (int i = 0; i < 32; i++) {
    if (Mode[i/4] == 3) {

#if defined(SDF_MAX)
  _quadsDataOut_check = _quadsDataOut_p4;
  _quadsDataOutEn_check = _quadsDataOutEn_p4;
#elif defined(SDF_MIN)
  _quadsDataOut_check = _quadsDataOut_p3;
  _quadsDataOutEn_check = _quadsDataOutEn_p3;
#else
  _quadsDataOut_check = _quadsDataOut_p3;
  _quadsDataOutEn_check = _quadsDataOutEn_p3;
#endif

      if (_quadsDataOutEn_check & (1U << i)) {
#ifdef POST_LAYOUT
        if ((i%4) == 2) {
          if (spiDesSdoIsHighZ[i/4]) {
            continue;
          }
        }
#endif
        if ((_quadsDataOut_check & (1U << i)) != (quads & (1U << i))) {
          printf("Shadow Model Error: quad bit number %d mismatch! expected:%x received:%x!\n", i, ((_quadsDataOut_check & (1U << i)) >> i), ((quads & (1U << i)) >> i));
          TestFailed;
          _test_fail = 1;
        } else {
          check_quads_counter[Mode[i/4]]++;
        }
      }
    } else {

#if defined(SDF_MAX)
  _quadsDataOut_check = _quadsDataOut_p3;
  _quadsDataOutEn_check = _quadsDataOutEn_p3;
#elif defined(SDF_MIN)
  _quadsDataOut_check = _quadsDataOut_p2;
  _quadsDataOutEn_check = _quadsDataOutEn_p2;
#else
  _quadsDataOut_check = _quadsDataOut_p2;
  _quadsDataOutEn_check = _quadsDataOutEn_p2;
#endif

      if (_quadsDataOutEn_check & (1U << i)) {
        if ((_quadsDataOut_check & (1U << i)) != (quads & (1U << i))) {
          printf("Shadow Model Error: quad bit number %d mismatch! expected:%x received:%x!\n", i, ((_quadsDataOut_check & (1U << i)) >> i), ((quads & (1U << i)) >> i));
          TestFailed;
          _test_fail = 1;
        } else {
          check_quads_counter[Mode[i/4]]++;
        }
      }
    }
  }
}

static void shadow_model_400M(const int signals, const int aligned_sample) {
    check_quads(aligned_sample);

    if (++counter_edge_400M == 16UL) {
        counter_edge_400M = 0UL;
    }

    __lock_p15 = _lock_p15;
    __lock_p9 = _lock_p9;
    __lock_p7 = _lock_p7;
    __lock_p3 = _lock_p3;
#ifdef POST_LAYOUT
    if (counter_edge_400M % 4 == 3UL) {
#else
    if (counter_edge_400M % 4 == 0UL) {
#endif
      _lock_p15 = _lock_p14;
      _lock_p14 = _lock_p13;
      _lock_p13 = _lock_p12;
      _lock_p12 = _lock_p11;
      _lock_p11 = _lock_p10;
      _lock_p10 = _lock_p9;
      _lock_p9 = _lock_p8;
      _lock_p8 = _lock_p7;
      _lock_p7 = _lock_p6;
      _lock_p6 = _lock_p5;
      _lock_p5 = _lock_p4;
      _lock_p4 = _lock_p3;
      _lock_p3 = _lock_p2;
      _lock_p2 = _lock_p1;
      _lock_p1 = _lock;
      if (waLock[0] && csLock[0]) {
        _lock = true;
      }
    }

    if (__lock_p9) {
      static bool _times[QUAD_COUNT];
      static bool first_time = true;

      if (first_time) {
          first_time = false;
          for (int k = 0; k < QUAD_COUNT; k++) {
              _times[k] = true;
          }
      }

      if (counter_edge_400M_in_temp % 8 == 0UL) {
        //static bool _1st_time = true;
        //if (_1st_time) {
        //  _1st_time = false;
        //} else {
          ComputeTxData();

#if 1
          _debug1 = quadsDataIn_p2;
          _debug2 = txData[0];
          _debug4 = quadsDataIn_16x;
          drive_debug1(_debug1, _debug2, _debug3, _debug4);
#endif

        //}
        for (int k = 0; k < 8; k++) {
          if (Mode[k] == 0) {
            if (_times[k]) {
              quadsDataIn &= ~(0x3UL << (k * 2));
              quadsDataIn |= (((quadsDataIn_16x & (0xcUL << (k * 4))) >> (k * 4 + 2)) << (k * 2));
              _times[k] = false;
            } else {
              quadsDataIn &= ~(0x3UL << (k * 2));
              quadsDataIn |= (((quadsDataIn_16x & (0x3UL << (k * 4))) >> (k * 4)) << (k * 2));
              _times[k] = true;
            }
          }
        }
        quadsDataIn_p2 = quadsDataIn_p1;
        quadsDataIn_p1 = quadsDataIn;
      }

      if (++counter_edge_400M_in_temp == 16UL) {
        counter_edge_400M_in_temp = 0UL;
      }
    }

    if (__lock_p3) {
      if (counter_edge_400M_out_temp % 8 == 0UL) {
        static bool _times = true;
        static uint32_t temp = 0U;
        if (_times) {
          _times = false;
#ifdef POST_LAYOUT
          temp = quadsDataOut_p6;
#else
          temp = quadsDataOut_p5;
#endif
        } else {
          _times = true;
          quadsDataOut_16x = 0U;
          for (int i = 0; i < 8; i++) {
            quadsDataOut_16x |= (((temp & (0x3U << (2 * i))) >> (2 * i)) << (4 * i + 2));
#ifdef POST_LAYOUT
            quadsDataOut_16x |= (((quadsDataOut_p6 & (0x3U << (2 * i))) >> (2 * i)) << (4 * i));
#else
            quadsDataOut_16x |= (((quadsDataOut_p5 & (0x3U << (2 * i))) >> (2 * i)) << (4 * i));
#endif
          }
        }
        quadsDataOut_p7 = quadsDataOut_p6;
        quadsDataOut_p6 = quadsDataOut_p5;
        quadsDataOut_p5 = quadsDataOut_p4;
        quadsDataOut_p4 = quadsDataOut_p3;
        quadsDataOut_p3 = quadsDataOut_p2;
        quadsDataOut_p2 = quadsDataOut_p1;
        quadsDataOut_p1 = quadsDataOut;
      }

      if (++counter_edge_400M_out_temp == 16UL) {
        counter_edge_400M_out_temp = 0UL;
      }
    }

#if 0
    drive_debug2(counter_edge_400M_out_phase, quadsDataOut_p6, quadsDataOut, dataOut[0]);
#endif

    if (__lock_p15) {
      driveQuads();
    }

    if (__lock_p7) {
      if (++counter_edge_400M_out_phase == 16UL) {
        counter_edge_400M_out_phase = 0UL;
      }
    }

    if (__lock_p9) {
      // SPI SDI must use the same timeline as the modeled CS and SCK.
      senseQuads(signals, aligned_sample);
    }

#if 0
    //_debug5 = (spiSerRawDataBit[7] << 7) | (spiSerRawDataBit[6] << 6) | (spiSerRawDataBit[5] << 5) | (spiSerRawDataBit[4] << 4) | (spiSerRawDataBit[3] << 3) | (spiSerRawDataBit[2] << 2) | (spiSerRawDataBit[1] << 1) | (spiSerRawDataBit[0] << 0);
    _debug5 = spi_ser_phase_counter[0];
    _debug6 = counter_edge_400M_in_phase;
    //_debug7 = (spiSerDataInputBit[7] << 7) | (spiSerDataInputBit[6] << 6) | (spiSerDataInputBit[5] << 5) | (spiSerDataInputBit[4] << 4) | (spiSerDataInputBit[3] << 3) | (spiSerDataInputBit[2] << 2) | (spiSerDataInputBit[1] << 1) | (spiSerDataInputBit[0] << 0);
    _debug7 = spi_ser_state[0];
    //_debug8 = quadsDataIn;
    _debug8 = spi_ser_bit_counter[0];
    drive_debug2(_debug5, _debug6, _debug7, _debug8);
#endif

    if (__lock_p7) {
      if (++counter_edge_400M_in_phase == 16UL) {
        counter_edge_400M_in_phase = 0UL;
      }
    }
}

extern "C" void shadow_model_400M_interface(const int signals) {
    shadow_model_400M(signals, signals);
}

extern "C" void shadow_model_400M_cpp_clock_interface(const int signals, const int phase) {
    static int previous_signals{};
    static int previous_phase{-1};
    const int model_phase = static_cast<int>(counter_edge_400M_out_phase);

    // If the DUT phase leads by one 400 MHz cycle, use the sample for the
    // model's phase for output checks and SPI SDI. GPIO uses the current pins.
    const bool output_phase_leads = _lock_p7 && phase == ((model_phase + 1) % 16)
                                          && previous_phase == model_phase;
    shadow_model_400M(signals, output_phase_leads ? previous_signals : signals);

    previous_signals = signals;
    previous_phase = phase;
}

extern "C" void shadow_model_fast_pos_rx_interface(const int signals) {
  uint8_t stream_line[1];
  stream_line[0] = (signals & 0x1UL) >> 0;

  for (int l = 0; l < 1; l++) {
    rec_data[l] |= (stream_line[l]? (1UL << (19 - bit_pos)) : 0UL);
  }

  if (++bit_pos > 19) {
    for (uint32_t l = 0; l < 1; l++) {
      wordAlignDataOut[l][1] = wordAlignDataOut[l][0];
      wordAlignDataOut[l][0] = rec_data[l];
      rec_data[l] = 0;
      bit_pos = 0;

      SyncCounter(l);
      WordAlignDetect(l);
      DeScramble(l);
    }
  }
}

extern "C" void shadow_model_fast_neg_rx_interface(const int signals) {
  uint8_t stream_line[4];
  stream_line[0] = (signals & 0x1UL) >> 0;

  for (int l = 0; l < 1; l++) {
    rec_data[l] |= (stream_line[l]? (1UL << (19 - bit_pos)) : 0UL);
  }

  bit_pos++;
}

static void check_midpoint_tx_bit(const int signals) {
  tx_midpoint_enabled = true;
  const uint32_t bit = signals & 1U;
  if(!tx_frame_started) {
    // The first active word begins with a 1 after the idle zeros.
    if(bit == 0) return;
    tx_frame_started = true;
  }

  if(tx_bit_pos == 0) {
    tx_word_available = !tx_expected_words.empty();
    if(tx_word_available) {
      txDataBuffered = tx_expected_words.front();
      tx_expected_words.pop_front();
    } else {
      printf("Shadow Model Error: no expected LVDS word for the current TX frame!\n");
      TestFailed;
      _test_fail = 1;
    }
  }

  if(tx_word_available) {
    const uint32_t expected = (txDataBuffered >> (19 - tx_bit_pos)) & 1U;
    check_tx(expected);
    if(bit == expected) {
      check_lvds_counter++;
    } else {
      printf("Shadow Model Error: lvds midpoint mismatch at bit %d! expected:%x received:%x!\n",
             tx_bit_pos, expected, bit);
      TestFailed;
      _test_fail = 1;
    }
  }

  if(++tx_bit_pos == 20) tx_bit_pos = 0;
}

extern "C" void shadow_model_fast_pos_tx_interface(const int signals) {
  if(signals & 2) {
    check_midpoint_tx_bit(signals);
    return;
  }

  static bool first_time = true;
  if (first_time) {
    first_time = false;
    txDataBuffered = txData[0];
  }
#if 1
  check_tx((txDataBuffered & (1UL << (19 - tx_bit_pos))) >> (19 - tx_bit_pos));
#endif
  if ((signals & 1UL) == ((txDataBuffered & (1UL << (19 - tx_bit_pos))) >> (19 - tx_bit_pos))) {
    check_lvds_counter++;
  } else  {
    printf("Shadow Model Error: lvds pos mismatch! expected:%x received:%x!\n", ((txDataBuffered & (1UL << (19 - tx_bit_pos))) >> (19 - tx_bit_pos)), (signals & 1UL));
    TestFailed;
    _test_fail = 1;
  }

  ++tx_bit_pos;
}

extern "C" void shadow_model_fast_neg_tx_interface(const int signals) {
  if(signals & 2) {
    check_midpoint_tx_bit(signals);
    return;
  }

#if 1
  check_tx((txDataBuffered & (1UL << (19 - tx_bit_pos))) >> (19 - tx_bit_pos));
#endif
  if ((signals & 1UL) == ((txDataBuffered & (1UL << (19 - tx_bit_pos))) >> (19 - tx_bit_pos))) {
    check_lvds_counter++;
  } else  {
    printf("Shadow Model Error: lvds neg mismatch! expected:%x received:%x!\n", ((txDataBuffered & (1UL << (19 - tx_bit_pos))) >> (19 - tx_bit_pos)), (signals & 1UL));
    TestFailed;
    _test_fail = 1;
  }

  if (++tx_bit_pos == 20) {
    tx_bit_pos = 0;
    txDataBuffered = txData[0];
  }
}

void SyncCounter(uint32_t l) {
  if(cnt[l] == (63-3)) {
    if(counterRst[l]) {
      csLock[l] = true;
    } else {
      csLock[l] = false;
    }
  }

  if(counterRst[l]) {
    cnt[l] = 63-2;
  } else {
    cnt[l]++;
    // 7bit cnt
    if(cnt[l] == (1<<7)) {
      cnt[l] = 0;
    }
  }

  if(!waLock[l]) {
    csLock[l] = false;
  } else {

  }

  counterRst[l] = false;
  if((refBitArray[l] & 0x3F) == 0x38) {
    counterRst[l] = true;
  }

  refBitArray[l] = (refBitArray[l] >> 1) | ((selectedData[l] & (1 << 10)) >> 5);
}

void WordAlignDetect(uint32_t l) {
  uint32_t mask1 = (1<<20)-1;
  uint32_t mask2 = 0;
  for(int i = 0; i < 21; i++) {
    data_arr[l][i] = ((wordAlignDataOut[l][0] & mask1) >> i)
      | ((wordAlignDataOut[l][1] & mask2) << (20 - i));
    mask1 -= (1<<i);
    mask2 += (1<<i);
  }

  if(waLock[l]) {
    selectedData[l] = data_arr[l][selectedIndex[l]];
  } else {
    selectedData[l] = 0;
  }

  waLock[l] = false;

  for(int i = 0; i < 21; i++) {
    if(alignCount_array[l][i] == 30) {
      selectedIndex[l] = i;
      waLock[l] = true;
      break;
    }
  }

  for(int i = 0; i < 21; i++) {
    if((data_arr[l][i] & (1 << 19)) && !(data_arr[l][i] & 1)) {
      if(alignCount_array[l][i] < 30) {
        alignCount_array[l][i]++;
      }
    } else {
      alignCount_array[l][i] = 0;
    }
  }
}

void DeScramble(uint32_t l) {
  dataOut_i[l] = scrambler.Decode(selectedData[l], cnt[l]);
  dataOut[l] = ((dataOut_i[l] & 0xFF) << 8) | ((dataOut_i[l] & 0xFF00) >> 8);
  if (waLock[l] && csLock[l]) {
    quadsDataOut = dataOut[l];
    //printf("ShadowModel data[%d] = 0x%x\n", l, dataOut[l]);
  }
}

uint8_t Scrambler(const uint8_t counter) {
  uint8_t res = 0;
  switch(counter) {
    case 0U:
      res = 0x00U;
      break;
    case 1U:
      res = 0x45U;
      break;
    case 2U:
      res = 0x0cU;
      break;
    case 3U:
      res = 0x33U;
      break;
    case 4U:
      res = 0x41U;
      break;
    case 5U:
      res = 0x1dU;
      break;
    case 6U:
      res = 0xfcU;
      break;
    case 7U:
      res = 0x45U;
      break;
    case 8U:
      res = 0x49U;
      break;
    case 9U:
      res = 0x3fU;
      break;
    case 10U:
      res = 0x72U;
      break;
    case 11U:
      res = 0x5cU;
      break;
    case 12U:
      res = 0xe1U;
      break;
    case 13U:
      res = 0xb9U;
      break;
    case 14U:
      res = 0x0cU;
      break;
    case 15U:
      res = 0x76U;
      break;
    case 16U:
      res = 0x4dU;
      break;
    case 17U:
      res = 0x2eU;
      break;
    case 18U:
      res = 0xbdU;
      break;
    case 19U:
      res = 0x58U;
      break;
    case 20U:
      res = 0xb5U;
      break;
    case 21U:
      res = 0x7aU;
      break;
    case 22U:
      res = 0x3bU;
      break;
    case 23U:
      res = 0x63U;
      break;
    case 24U:
      res = 0x93U;
      break;
    case 25U:
      res = 0xe5U;
      break;
    case 26U:
      res = 0xedU;
      break;
    case 27U:
      res = 0xcfU;
      break;
    case 28U:
      res = 0x41U;
      break;
    case 29U:
      res = 0x58U;
      break;
    case 30U:
      res = 0xf0U;
      break;
    case 31U:
      res = 0x76U;
      break;
    case 32U:
      res = 0x08U;
      break;
    case 33U:
      res = 0x22U;
      break;
    case 34U:
      res = 0x8eU;
      break;
    case 35U:
      res = 0x19U;
      break;
    case 36U:
      res = 0xa8U;
      break;
    case 37U:
      res = 0x86U;
      break;
    case 38U:
      res = 0x7eU;
      break;
    case 39U:
      res = 0x2aU;
      break;
    case 40U:
      res = 0xacU;
      break;
    case 41U:
      res = 0x97U;
      break;
    case 42U:
      res = 0xb1U;
      break;
    case 43U:
      res = 0x2eU;
      break;
    case 44U:
      res = 0xf8U;
      break;
    case 45U:
      res = 0x54U;
      break;
    case 46U:
      res = 0x86U;
      break;
    case 47U:
      res = 0x3bU;
      break;
    case 48U:
      res = 0x26U;
      break;
    case 49U:
      res = 0x9fU;
      break;
    case 50U:
      res = 0xd6U;
      break;
    case 51U:
      res = 0xacU;
      break;
    case 52U:
      res = 0xd2U;
      break;
    case 53U:
      res = 0xbdU;
      break;
    case 54U:
      res = 0x1dU;
      break;
    case 55U:
      res = 0xb9U;
      break;
    case 56U:
      res = 0x49U;
      break;
    case 57U:
      res = 0x7aU;
      break;
    case 58U:
      res = 0x7eU;
      break;
    case 59U:
      res = 0x6fU;
      break;
    case 60U:
      res = 0xa0U;
      break;
    case 61U:
      res = 0xa0U;
      break;
    case 62U:
      res = 0xa4U;
      break;
    case 63U:
      res = 0xf0U;
      break;
    case 64U:
      res = 0x33U;
      break;
    case 65U:
      res = 0x04U;
      break;
    case 66U:
      res = 0x11U;
      break;
    case 67U:
      res = 0xcfU;
      break;
    case 68U:
      res = 0x04U;
      break;
    case 69U:
      res = 0x54U;
      break;
    case 70U:
      res = 0xc3U;
      break;
    case 71U:
      res = 0x37U;
      break;
    case 72U:
      res = 0x15U;
      break;
    case 73U:
      res = 0xdeU;
      break;
    case 74U:
      res = 0xcbU;
      break;
    case 75U:
      res = 0x50U;
      break;
    case 76U:
      res = 0x97U;
      break;
    case 77U:
      res = 0xf4U;
      break;
    case 78U:
      res = 0x22U;
      break;
    case 79U:
      res = 0xcbU;
      break;
    case 80U:
      res = 0x15U;
      break;
    case 81U:
      res = 0x9bU;
      break;
    case 82U:
      res = 0xc7U;
      break;
    case 83U:
      res = 0x63U;
      break;
    case 84U:
      res = 0xd6U;
      break;
    case 85U:
      res = 0xe9U;
      break;
    case 86U:
      res = 0xdeU;
      break;
    case 87U:
      res = 0x8eU;
      break;
    case 88U:
      res = 0x5cU;
      break;
    case 89U:
      res = 0xa4U;
      break;
    case 90U:
      res = 0xb5U;
      break;
    case 91U:
      res = 0x3fU;
      break;
    case 92U:
      res = 0x37U;
      break;
    case 93U:
      res = 0x50U;
      break;
    case 94U:
      res = 0xd2U;
      break;
    case 95U:
      res = 0xf8U;
      break;
    case 96U:
      res = 0x11U;
      break;
    case 97U:
      res = 0x8aU;
      break;
    case 98U:
      res = 0x08U;
      break;
    case 99U:
      res = 0x67U;
      break;
    case 100U:
      res = 0x82U;
      break;
    case 101U:
      res = 0x2aU;
      break;
    case 102U:
      res = 0xe9U;
      break;
    case 103U:
      res = 0x9bU;
      break;
    case 104U:
      res = 0x82U;
      break;
    case 105U:
      res = 0x6fU;
      break;
    case 106U:
      res = 0xe5U;
      break;
    case 107U:
      res = 0xa8U;
      break;
    case 108U:
      res = 0xc3U;
      break;
    case 109U:
      res = 0x72U;
      break;
    case 110U:
      res = 0x19U;
      break;
    case 111U:
      res = 0xedU;
      break;
    case 112U:
      res = 0x8aU;
      break;
    case 113U:
      res = 0x4dU;
      break;
    case 114U:
      res = 0x6bU;
      break;
    case 115U:
      res = 0xb1U;
      break;
    case 116U:
      res = 0x6bU;
      break;
    case 117U:
      res = 0xf4U;
      break;
    case 118U:
      res = 0x67U;
      break;
    case 119U:
      res = 0xc7U;
      break;
    case 120U:
      res = 0x26U;
      break;
    case 121U:
      res = 0xdaU;
      break;
    case 122U:
      res = 0xdaU;
      break;
    case 123U:
      res = 0x9fU;
      break;
    case 124U:
      res = 0x93U;
      break;
    case 125U:
      res = 0xa0U;
      break;
    case 126U:
      res = 0xe1U;
      break;
    default:
      res = 0xfc;
      break;
  }
  return res;
}

uint32_t permute(uint16_t d, uint16_t negate, uint16_t cnt) {
  uint32_t res = 0;
  switch(cnt) {
    case 0U:
      if (negate) {
        d = ~d;
        res |= (1UL << 3);
      } else {
        res |= (0UL << 3);
      }
      res |= (((d & (1UL << 5)) >> 5) << 0);
      res |= (((d & (1UL << 6)) >> 6) << 1);
      res |= (((d & (1UL << 7)) >> 7) << 2);
      res |= (((d & (1UL << 8)) >> 8) << 4);
      res |= (((d & (1UL << 9)) >> 9) << 5);
      res |= (((d & (1UL << 10)) >> 10) << 6);
      res |= (((d & (1UL << 11)) >> 11) << 7);
      res |= (((d & (1UL << 12)) >> 12) << 8);
      res |= (((d & (1UL << 13)) >> 13) << 9);
      res |= (((d & (1UL << 14)) >> 14) << 10);
      res |= (((d & (1UL << 15)) >> 15) << 11);
      res |= (((d & (1UL << 0)) >> 0) << 12);
      res |= (((d & (1UL << 1)) >> 1) << 13);
      res |= (((d & (1UL << 2)) >> 2) << 14);
      res |= (((d & (1UL << 3)) >> 3) << 15);
      res |= (((d & (1UL << 4)) >> 4) << 16);
      break;
    case 1U:
      if (negate) {
        d = ~d;
        res |= (1UL << 12);
      } else {
        res |= (0UL << 12);
      }
      res |= (((d & (1UL << 1)) >> 1) << 0);
      res |= (((d & (1UL << 3)) >> 3) << 1);
      res |= (((d & (1UL << 5)) >> 5) << 2);
      res |= (((d & (1UL << 7)) >> 7) << 3);
      res |= (((d & (1UL << 8)) >> 8) << 4);
      res |= (((d & (1UL << 10)) >> 10) << 5);
      res |= (((d & (1UL << 12)) >> 12) << 6);
      res |= (((d & (1UL << 14)) >> 14) << 7);
      res |= (((d & (1UL << 0)) >> 0) << 8);
      res |= (((d & (1UL << 2)) >> 2) << 9);
      res |= (((d & (1UL << 4)) >> 4) << 10);
      res |= (((d & (1UL << 6)) >> 6) << 11);
      res |= (((d & (1UL << 9)) >> 9) << 13);
      res |= (((d & (1UL << 11)) >> 11) << 14);
      res |= (((d & (1UL << 13)) >> 13) << 15);
      res |= (((d & (1UL << 15)) >> 15) << 16);
      break;
    case 2U:
      if (negate) {
        d = ~d;
        res |= (1UL << 11);
      } else {
        res |= (0UL << 11);
      }
      res |= (((d & (1UL << 3)) >> 3) << 0);
      res |= (((d & (1UL << 5)) >> 5) << 1);
      res |= (((d & (1UL << 7)) >> 7) << 2);
      res |= (((d & (1UL << 8)) >> 8) << 3);
      res |= (((d & (1UL << 10)) >> 10) << 4);
      res |= (((d & (1UL << 12)) >> 12) << 5);
      res |= (((d & (1UL << 14)) >> 14) << 6);
      res |= (((d & (1UL << 0)) >> 0) << 7);
      res |= (((d & (1UL << 2)) >> 2) << 8);
      res |= (((d & (1UL << 4)) >> 4) << 9);
      res |= (((d & (1UL << 6)) >> 6) << 10);
      res |= (((d & (1UL << 9)) >> 9) << 12);
      res |= (((d & (1UL << 11)) >> 11) << 13);
      res |= (((d & (1UL << 13)) >> 13) << 14);
      res |= (((d & (1UL << 15)) >> 15) << 15);
      res |= (((d & (1UL << 1)) >> 1) << 16);
      break;
    case 3U:
      if (negate) {
        d = ~d;
        res |= (1UL << 9);
      } else {
        res |= (0UL << 9);
      }
      res |= (((d & (1UL << 7)) >> 7) << 0);
      res |= (((d & (1UL << 8)) >> 8) << 1);
      res |= (((d & (1UL << 10)) >> 10) << 2);
      res |= (((d & (1UL << 12)) >> 12) << 3);
      res |= (((d & (1UL << 14)) >> 14) << 4);
      res |= (((d & (1UL << 0)) >> 0) << 5);
      res |= (((d & (1UL << 2)) >> 2) << 6);
      res |= (((d & (1UL << 4)) >> 4) << 7);
      res |= (((d & (1UL << 6)) >> 6) << 8);
      res |= (((d & (1UL << 9)) >> 9) << 10);
      res |= (((d & (1UL << 11)) >> 11) << 11);
      res |= (((d & (1UL << 13)) >> 13) << 12);
      res |= (((d & (1UL << 15)) >> 15) << 13);
      res |= (((d & (1UL << 1)) >> 1) << 14);
      res |= (((d & (1UL << 3)) >> 3) << 15);
      res |= (((d & (1UL << 5)) >> 5) << 16);
      break;
    case 4U:
      if (negate) {
        d = ~d;
        res |= (1UL << 7);
      } else {
        res |= (0UL << 7);
      }
      res |= (((d & (1UL << 10)) >> 10) << 0);
      res |= (((d & (1UL << 12)) >> 12) << 1);
      res |= (((d & (1UL << 14)) >> 14) << 2);
      res |= (((d & (1UL << 0)) >> 0) << 3);
      res |= (((d & (1UL << 2)) >> 2) << 4);
      res |= (((d & (1UL << 4)) >> 4) << 5);
      res |= (((d & (1UL << 6)) >> 6) << 6);
      res |= (((d & (1UL << 9)) >> 9) << 8);
      res |= (((d & (1UL << 11)) >> 11) << 9);
      res |= (((d & (1UL << 13)) >> 13) << 10);
      res |= (((d & (1UL << 15)) >> 15) << 11);
      res |= (((d & (1UL << 1)) >> 1) << 12);
      res |= (((d & (1UL << 3)) >> 3) << 13);
      res |= (((d & (1UL << 5)) >> 5) << 14);
      res |= (((d & (1UL << 7)) >> 7) << 15);
      res |= (((d & (1UL << 8)) >> 8) << 16);
      break;
    case 5U:
      if (negate) {
        d = ~d;
        res |= (1UL << 4);
      } else {
        res |= (0UL << 4);
      }
      res |= (((d & (1UL << 0)) >> 0) << 0);
      res |= (((d & (1UL << 2)) >> 2) << 1);
      res |= (((d & (1UL << 4)) >> 4) << 2);
      res |= (((d & (1UL << 6)) >> 6) << 3);
      res |= (((d & (1UL << 9)) >> 9) << 5);
      res |= (((d & (1UL << 11)) >> 11) << 6);
      res |= (((d & (1UL << 13)) >> 13) << 7);
      res |= (((d & (1UL << 15)) >> 15) << 8);
      res |= (((d & (1UL << 1)) >> 1) << 9);
      res |= (((d & (1UL << 3)) >> 3) << 10);
      res |= (((d & (1UL << 5)) >> 5) << 11);
      res |= (((d & (1UL << 7)) >> 7) << 12);
      res |= (((d & (1UL << 8)) >> 8) << 13);
      res |= (((d & (1UL << 10)) >> 10) << 14);
      res |= (((d & (1UL << 12)) >> 12) << 15);
      res |= (((d & (1UL << 14)) >> 14) << 16);
      break;
    case 6U:
      if (negate) {
        d = ~d;
        res |= (1UL << 3);
      } else {
        res |= (0UL << 3);
      }
      res |= (((d & (1UL << 2)) >> 2) << 0);
      res |= (((d & (1UL << 4)) >> 4) << 1);
      res |= (((d & (1UL << 6)) >> 6) << 2);
      res |= (((d & (1UL << 9)) >> 9) << 4);
      res |= (((d & (1UL << 11)) >> 11) << 5);
      res |= (((d & (1UL << 13)) >> 13) << 6);
      res |= (((d & (1UL << 15)) >> 15) << 7);
      res |= (((d & (1UL << 1)) >> 1) << 8);
      res |= (((d & (1UL << 3)) >> 3) << 9);
      res |= (((d & (1UL << 5)) >> 5) << 10);
      res |= (((d & (1UL << 7)) >> 7) << 11);
      res |= (((d & (1UL << 8)) >> 8) << 12);
      res |= (((d & (1UL << 10)) >> 10) << 13);
      res |= (((d & (1UL << 12)) >> 12) << 14);
      res |= (((d & (1UL << 14)) >> 14) << 15);
      res |= (((d & (1UL << 0)) >> 0) << 16);
      break;
    case 7U:
      if (negate) {
        d = ~d;
        res |= (1UL << 1);
      } else {
        res |= (0UL << 1);
      }
      res |= (((d & (1UL << 6)) >> 6) << 0);
      res |= (((d & (1UL << 9)) >> 9) << 2);
      res |= (((d & (1UL << 11)) >> 11) << 3);
      res |= (((d & (1UL << 13)) >> 13) << 4);
      res |= (((d & (1UL << 15)) >> 15) << 5);
      res |= (((d & (1UL << 1)) >> 1) << 6);
      res |= (((d & (1UL << 3)) >> 3) << 7);
      res |= (((d & (1UL << 5)) >> 5) << 8);
      res |= (((d & (1UL << 7)) >> 7) << 9);
      res |= (((d & (1UL << 8)) >> 8) << 10);
      res |= (((d & (1UL << 10)) >> 10) << 11);
      res |= (((d & (1UL << 12)) >> 12) << 12);
      res |= (((d & (1UL << 14)) >> 14) << 13);
      res |= (((d & (1UL << 0)) >> 0) << 14);
      res |= (((d & (1UL << 2)) >> 2) << 15);
      res |= (((d & (1UL << 4)) >> 4) << 16);
      break;
    case 8U:
      if (negate) {
        d = ~d;
        res |= (1UL << 16);
      } else {
        res |= (0UL << 16);
      }
      res |= (((d & (1UL << 9)) >> 9) << 0);
      res |= (((d & (1UL << 11)) >> 11) << 1);
      res |= (((d & (1UL << 13)) >> 13) << 2);
      res |= (((d & (1UL << 15)) >> 15) << 3);
      res |= (((d & (1UL << 1)) >> 1) << 4);
      res |= (((d & (1UL << 3)) >> 3) << 5);
      res |= (((d & (1UL << 5)) >> 5) << 6);
      res |= (((d & (1UL << 7)) >> 7) << 7);
      res |= (((d & (1UL << 8)) >> 8) << 8);
      res |= (((d & (1UL << 10)) >> 10) << 9);
      res |= (((d & (1UL << 12)) >> 12) << 10);
      res |= (((d & (1UL << 14)) >> 14) << 11);
      res |= (((d & (1UL << 0)) >> 0) << 12);
      res |= (((d & (1UL << 2)) >> 2) << 13);
      res |= (((d & (1UL << 4)) >> 4) << 14);
      res |= (((d & (1UL << 6)) >> 6) << 15);
      break;
    case 9U:
      if (negate) {
        d = ~d;
        res |= (1UL << 8);
      } else {
        res |= (0UL << 8);
      }
      res |= (((d & (1UL << 15)) >> 15) << 0);
      res |= (((d & (1UL << 14)) >> 14) << 1);
      res |= (((d & (1UL << 13)) >> 13) << 2);
      res |= (((d & (1UL << 12)) >> 12) << 3);
      res |= (((d & (1UL << 11)) >> 11) << 4);
      res |= (((d & (1UL << 10)) >> 10) << 5);
      res |= (((d & (1UL << 9)) >> 9) << 6);
      res |= (((d & (1UL << 8)) >> 8) << 7);
      res |= (((d & (1UL << 7)) >> 7) << 9);
      res |= (((d & (1UL << 6)) >> 6) << 10);
      res |= (((d & (1UL << 5)) >> 5) << 11);
      res |= (((d & (1UL << 4)) >> 4) << 12);
      res |= (((d & (1UL << 3)) >> 3) << 13);
      res |= (((d & (1UL << 2)) >> 2) << 14);
      res |= (((d & (1UL << 1)) >> 1) << 15);
      res |= (((d & (1UL << 0)) >> 0) << 16);
      break;
    case 10U:
      if (negate) {
        d = ~d;
        res |= (1UL << 7);
      } else {
        res |= (0UL << 7);
      }
      res |= (((d & (1UL << 14)) >> 14) << 0);
      res |= (((d & (1UL << 13)) >> 13) << 1);
      res |= (((d & (1UL << 12)) >> 12) << 2);
      res |= (((d & (1UL << 11)) >> 11) << 3);
      res |= (((d & (1UL << 10)) >> 10) << 4);
      res |= (((d & (1UL << 9)) >> 9) << 5);
      res |= (((d & (1UL << 8)) >> 8) << 6);
      res |= (((d & (1UL << 7)) >> 7) << 8);
      res |= (((d & (1UL << 6)) >> 6) << 9);
      res |= (((d & (1UL << 5)) >> 5) << 10);
      res |= (((d & (1UL << 4)) >> 4) << 11);
      res |= (((d & (1UL << 3)) >> 3) << 12);
      res |= (((d & (1UL << 2)) >> 2) << 13);
      res |= (((d & (1UL << 1)) >> 1) << 14);
      res |= (((d & (1UL << 0)) >> 0) << 15);
      res |= (((d & (1UL << 15)) >> 15) << 16);
      break;
    case 11U:
      if (negate) {
        d = ~d;
        res |= (1UL << 5);
      } else {
        res |= (0UL << 5);
      }
      res |= (((d & (1UL << 12)) >> 12) << 0);
      res |= (((d & (1UL << 11)) >> 11) << 1);
      res |= (((d & (1UL << 10)) >> 10) << 2);
      res |= (((d & (1UL << 9)) >> 9) << 3);
      res |= (((d & (1UL << 8)) >> 8) << 4);
      res |= (((d & (1UL << 7)) >> 7) << 6);
      res |= (((d & (1UL << 6)) >> 6) << 7);
      res |= (((d & (1UL << 5)) >> 5) << 8);
      res |= (((d & (1UL << 4)) >> 4) << 9);
      res |= (((d & (1UL << 3)) >> 3) << 10);
      res |= (((d & (1UL << 2)) >> 2) << 11);
      res |= (((d & (1UL << 1)) >> 1) << 12);
      res |= (((d & (1UL << 0)) >> 0) << 13);
      res |= (((d & (1UL << 15)) >> 15) << 14);
      res |= (((d & (1UL << 14)) >> 14) << 15);
      res |= (((d & (1UL << 13)) >> 13) << 16);
      break;
    case 12U:
      if (negate) {
        d = ~d;
        res |= (1UL << 3);
      } else {
        res |= (0UL << 3);
      }
      res |= (((d & (1UL << 10)) >> 10) << 0);
      res |= (((d & (1UL << 9)) >> 9) << 1);
      res |= (((d & (1UL << 8)) >> 8) << 2);
      res |= (((d & (1UL << 7)) >> 7) << 4);
      res |= (((d & (1UL << 6)) >> 6) << 5);
      res |= (((d & (1UL << 5)) >> 5) << 6);
      res |= (((d & (1UL << 4)) >> 4) << 7);
      res |= (((d & (1UL << 3)) >> 3) << 8);
      res |= (((d & (1UL << 2)) >> 2) << 9);
      res |= (((d & (1UL << 1)) >> 1) << 10);
      res |= (((d & (1UL << 0)) >> 0) << 11);
      res |= (((d & (1UL << 15)) >> 15) << 12);
      res |= (((d & (1UL << 14)) >> 14) << 13);
      res |= (((d & (1UL << 13)) >> 13) << 14);
      res |= (((d & (1UL << 12)) >> 12) << 15);
      res |= (((d & (1UL << 11)) >> 11) << 16);
      break;
    case 13U:
      if (negate) {
        d = ~d;
        res |= (1UL << 8);
      } else {
        res |= (0UL << 8);
      }
      res |= (((d & (1UL << 0)) >> 0) << 0);
      res |= (((d & (1UL << 1)) >> 1) << 1);
      res |= (((d & (1UL << 2)) >> 2) << 2);
      res |= (((d & (1UL << 3)) >> 3) << 3);
      res |= (((d & (1UL << 4)) >> 4) << 4);
      res |= (((d & (1UL << 5)) >> 5) << 5);
      res |= (((d & (1UL << 6)) >> 6) << 6);
      res |= (((d & (1UL << 7)) >> 7) << 7);
      res |= (((d & (1UL << 8)) >> 8) << 9);
      res |= (((d & (1UL << 9)) >> 9) << 10);
      res |= (((d & (1UL << 10)) >> 10) << 11);
      res |= (((d & (1UL << 11)) >> 11) << 12);
      res |= (((d & (1UL << 12)) >> 12) << 13);
      res |= (((d & (1UL << 13)) >> 13) << 14);
      res |= (((d & (1UL << 14)) >> 14) << 15);
      res |= (((d & (1UL << 15)) >> 15) << 16);
      break;
    case 14U:
      if (negate) {
        d = ~d;
        res |= (1UL << 7);
      } else {
        res |= (0UL << 7);
      }
      res |= (((d & (1UL << 1)) >> 1) << 0);
      res |= (((d & (1UL << 2)) >> 2) << 1);
      res |= (((d & (1UL << 3)) >> 3) << 2);
      res |= (((d & (1UL << 4)) >> 4) << 3);
      res |= (((d & (1UL << 5)) >> 5) << 4);
      res |= (((d & (1UL << 6)) >> 6) << 5);
      res |= (((d & (1UL << 7)) >> 7) << 6);
      res |= (((d & (1UL << 8)) >> 8) << 8);
      res |= (((d & (1UL << 9)) >> 9) << 9);
      res |= (((d & (1UL << 10)) >> 10) << 10);
      res |= (((d & (1UL << 11)) >> 11) << 11);
      res |= (((d & (1UL << 12)) >> 12) << 12);
      res |= (((d & (1UL << 13)) >> 13) << 13);
      res |= (((d & (1UL << 14)) >> 14) << 14);
      res |= (((d & (1UL << 15)) >> 15) << 15);
      res |= (((d & (1UL << 0)) >> 0) << 16);
      break;
    default:
      if (negate) {
        d = ~d;
        res |= (1UL << 5);
      } else {
        res |= (0UL << 5);
      }
      res |= (((d & (1UL << 3)) >> 3) << 0);
      res |= (((d & (1UL << 4)) >> 4) << 1);
      res |= (((d & (1UL << 5)) >> 5) << 2);
      res |= (((d & (1UL << 6)) >> 6) << 3);
      res |= (((d & (1UL << 7)) >> 7) << 4);
      res |= (((d & (1UL << 8)) >> 8) << 6);
      res |= (((d & (1UL << 9)) >> 9) << 7);
      res |= (((d & (1UL << 10)) >> 10) << 8);
      res |= (((d & (1UL << 11)) >> 11) << 9);
      res |= (((d & (1UL << 12)) >> 12) << 10);
      res |= (((d & (1UL << 13)) >> 13) << 11);
      res |= (((d & (1UL << 14)) >> 14) << 12);
      res |= (((d & (1UL << 15)) >> 15) << 13);
      res |= (((d & (1UL << 0)) >> 0) << 14);
      res |= (((d & (1UL << 1)) >> 1) << 15);
      res |= (((d & (1UL << 2)) >> 2) << 16);
      break;
  }
  return res;
}

uint8_t ref_bit(uint8_t cnt) {
  uint8_t res = 0U;
  switch(cnt) {
    case 0U:
      res = 1U;
      break;
    case 1U:
      res = 0U;
      break;
    case 2U:
      res = 1U;
      break;
    case 3U:
      res = 0U;
      break;
    case 4U:
      res = 1U;
      break;
    case 5U:
      res = 0U;
      break;
    case 6U:
      res = 1U;
      break;
    case 7U:
      res = 0U;
      break;
    case 8U:
      res = 1U;
      break;
    case 9U:
      res = 0U;
      break;
    case 10U:
      res = 1U;
      break;
    case 11U:
      res = 0U;
      break;
    case 12U:
      res = 1U;
      break;
    case 13U:
      res = 0U;
      break;
    case 14U:
      res = 1U;
      break;
    case 15U:
      res = 0U;
      break;
    case 16U:
      res = 1U;
      break;
    case 17U:
      res = 0U;
      break;
    case 18U:
      res = 1U;
      break;
    case 19U:
      res = 0U;
      break;
    case 20U:
      res = 1U;
      break;
    case 21U:
      res = 0U;
      break;
    case 22U:
      res = 1U;
      break;
    case 23U:
      res = 0U;
      break;
    case 24U:
      res = 1U;
      break;
    case 25U:
      res = 0U;
      break;
    case 26U:
      res = 1U;
      break;
    case 27U:
      res = 0U;
      break;
    case 28U:
      res = 1U;
      break;
    case 29U:
      res = 0U;
      break;
    case 30U:
      res = 1U;
      break;
    case 31U:
      res = 0U;
      break;
    case 32U:
      res = 1U;
      break;
    case 33U:
      res = 0U;
      break;
    case 34U:
      res = 1U;
      break;
    case 35U:
      res = 0U;
      break;
    case 36U:
      res = 1U;
      break;
    case 37U:
      res = 0U;
      break;
    case 38U:
      res = 1U;
      break;
    case 39U:
      res = 0U;
      break;
    case 40U:
      res = 1U;
      break;
    case 41U:
      res = 0U;
      break;
    case 42U:
      res = 1U;
      break;
    case 43U:
      res = 0U;
      break;
    case 44U:
      res = 1U;
      break;
    case 45U:
      res = 0U;
      break;
    case 46U:
      res = 1U;
      break;
    case 47U:
      res = 0U;
      break;
    case 48U:
      res = 1U;
      break;
    case 49U:
      res = 0U;
      break;
    case 50U:
      res = 1U;
      break;
    case 51U:
      res = 0U;
      break;
    case 52U:
      res = 1U;
      break;
    case 53U:
      res = 0U;
      break;
    case 54U:
      res = 0U;
      break;
    case 55U:
      res = 0U;
      break;
    case 56U:
      res = 1U;
      break;
    case 57U:
      res = 1U;
      break;
    case 58U:
      res = 1U;
      break;
    case 59U:
      res = 0U;
      break;
    case 60U:
      res = 1U;
      break;
    case 61U:
      res = 0U;
      break;
    case 62U:
      res = 1U;
      break;
    case 63U:
      res = 0U;
      break;
    case 64U:
      res = 1U;
      break;
    case 65U:
      res = 0U;
      break;
    case 66U:
      res = 1U;
      break;
    case 67U:
      res = 0U;
      break;
    case 68U:
      res = 1U;
      break;
    case 69U:
      res = 0U;
      break;
    case 70U:
      res = 1U;
      break;
    case 71U:
      res = 0U;
      break;
    case 72U:
      res = 1U;
      break;
    case 73U:
      res = 0U;
      break;
    case 74U:
      res = 1U;
      break;
    case 75U:
      res = 0U;
      break;
    case 76U:
      res = 1U;
      break;
    case 77U:
      res = 0U;
      break;
    case 78U:
      res = 1U;
      break;
    case 79U:
      res = 0U;
      break;
    case 80U:
      res = 1U;
      break;
    case 81U:
      res = 0U;
      break;
    case 82U:
      res = 1U;
      break;
    case 83U:
      res = 0U;
      break;
    case 84U:
      res = 1U;
      break;
    case 85U:
      res = 0U;
      break;
    case 86U:
      res = 1U;
      break;
    case 87U:
      res = 0U;
      break;
    case 88U:
      res = 1U;
      break;
    case 89U:
      res = 0U;
      break;
    case 90U:
      res = 1U;
      break;
    case 91U:
      res = 0U;
      break;
    case 92U:
      res = 1U;
      break;
    case 93U:
      res = 0U;
      break;
    case 94U:
      res = 1U;
      break;
    case 95U:
      res = 0U;
      break;
    case 96U:
      res = 1U;
      break;
    case 97U:
      res = 0U;
      break;
    case 98U:
      res = 1U;
      break;
    case 99U:
      res = 0U;
      break;
    case 100U:
      res = 1U;
      break;
    case 101U:
      res = 0U;
      break;
    case 102U:
      res = 1U;
      break;
    case 103U:
      res = 0U;
      break;
    case 104U:
      res = 1U;
      break;
    case 105U:
      res = 0U;
      break;
    case 106U:
      res = 1U;
      break;
    case 107U:
      res = 0U;
      break;
    case 108U:
      res = 1U;
      break;
    case 109U:
      res = 0U;
      break;
    case 110U:
      res = 1U;
      break;
    case 111U:
      res = 0U;
      break;
    case 112U:
      res = 1U;
      break;
    case 113U:
      res = 0U;
      break;
    case 114U:
      res = 1U;
      break;
    case 115U:
      res = 0U;
      break;
    case 116U:
      res = 1U;
      break;
    case 117U:
      res = 0U;
      break;
    case 118U:
      res = 1U;
      break;
    case 119U:
      res = 0U;
      break;
    case 120U:
      res = 1U;
      break;
    case 121U:
      res = 0U;
      break;
    case 122U:
      res = 1U;
      break;
    case 123U:
      res = 0U;
      break;
    case 124U:
      res = 1U;
      break;
    case 125U:
      res = 0U;
      break;
    case 126U:
      res = 1U;
      break;
    default:
      res = 0U;
      break;
  }
  return res;
}
