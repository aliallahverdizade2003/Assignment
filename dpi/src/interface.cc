#include "log.hh"

#include <vector>
#include <iostream>
#include <fstream>
#include <svdpi.h>
#include <cstring>
#include <sstream>


// tbench functions
extern "C" void sim_exit(int code);

#define QUAD_COUNT 8

static uint32_t Cs_Activated_Delay[QUAD_COUNT];
static uint32_t Pads_driving_strength[QUAD_COUNT];
static uint32_t Output_phase[QUAD_COUNT];
static uint32_t Input_phase[QUAD_COUNT];
static uint32_t SPI_clkDiv[QUAD_COUNT];
static uint32_t Cs_Active_Level[QUAD_COUNT];
static uint32_t Byte_num[QUAD_COUNT];
static uint32_t SPI_clkInv[QUAD_COUNT];
static uint32_t Mode[QUAD_COUNT];
static uint32_t OE[QUAD_COUNT];

static uint32_t Clock_driving_strength;
static uint32_t Debug_select;
static uint32_t Reserved;

int bin2dec(long long number) {
  int decimal = 0, base = 1;

  long long binary = number;

  while (binary > 0LL) {
      int lastDigit = binary % 10;     // Get the last digit (0 or 1)
      decimal += lastDigit * base;     // Add to decimal using base value
      base *= 2;                       // Increase base (2^1, 2^2, ...)
      binary /= 10LL;                  // Remove last digit
  }

  return decimal;
}

extern "C" void checker_interface(const svOpenArrayHandle ptr, int finish_on_passed) {
    const int* input_array = static_cast<const int*>(svGetArrayPtr(ptr));

    bool passed = true;

    int i = 0;
    int j = 0;
    std::ifstream file("./params.txt");
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            if (strcmp(line.c_str(), "end") == 0) {
              i++;
            } else if (i < 8) {
              std::istringstream iss(line);
              std::string name;
              int bits;
              long long value;
              if (!(iss >> name >> bits >> value)) {
                printf("Error parsing line: %s\n", line.c_str());
              }

              if ((j % 11) == 0) {
                Cs_Activated_Delay[i] = bin2dec(value);
              } else if ((j % 11) == 1) {
                Pads_driving_strength[i] = bin2dec(value);
              } else if ((j % 11) == 2) {
                Output_phase[i] = bin2dec(value);
              } else if ((j % 11) == 3) {
                Input_phase[i] = bin2dec(value);
              } else if ((j % 11) == 4) {
                SPI_clkDiv[i] = bin2dec(value);
              } else if ((j % 11) == 5) {
                Cs_Active_Level[i] = bin2dec(value);
              } else if ((j % 11) == 6) {
                Byte_num[i] = bin2dec(value);
              } else if ((j % 11) == 7) {
                SPI_clkInv[i] = bin2dec(value);
              } else if ((j % 11) == 8) {
                Mode[i] = bin2dec(value);
              } else if ((j % 11) == 9) {
                OE[i] = bin2dec(value);
              }
              j++;
              j %= 10;
            } else {
              std::istringstream iss(line);
              std::string name;
              int bits;
              long long value;
              if (!(iss >> name >> bits >> value)) {
                printf("Error parsing line: %s\n", line.c_str());
              }
              if((j % 3) == 0) {
                Reserved = bin2dec(value);
              } else if ((j % 3) == 1) {
                Debug_select = bin2dec(value);
              } else if ((j % 3) == 2) {
                Clock_driving_strength = bin2dec(value);
              }
              j++;
            }
        }
        file.close();
    }

    uint32_t _Cs_Activated_Delay[QUAD_COUNT];
    uint32_t _Pads_driving_strength[QUAD_COUNT];
    uint32_t _Output_phase[QUAD_COUNT];
    uint32_t _Input_phase[QUAD_COUNT];
    uint32_t _SPI_clkDiv[QUAD_COUNT];
    uint32_t _Cs_Active_Level[QUAD_COUNT];
    uint32_t _Byte_num[QUAD_COUNT];
    uint32_t _SPI_clkInv[QUAD_COUNT];
    uint32_t _Mode[QUAD_COUNT];
    uint32_t _OE[QUAD_COUNT];

    uint32_t _Clock_driving_strength;
    uint32_t _Debug_select;
    uint32_t _Reserved;

    for (int k = 0; k < QUAD_COUNT; k++) {
        _OE[k] = input_array[k] & 0x1UL;
        _Mode[k] = (input_array[k] & 0x6UL) >> 1;
        _SPI_clkInv[k] = (input_array[k] & 0x8UL) >> 3;
        _Byte_num[k] = (input_array[k] & 0x7f0UL) >> 4;
        _Cs_Active_Level[k] = (input_array[k] & 0x800UL) >> 11;
        _SPI_clkDiv[k] = (input_array[k] & 0xff000UL) >> 12;
        _Input_phase[k] = (input_array[k] & 0x3ff00000UL) >> 20;
        _Output_phase[k] = (input_array[k] & 0xc0000000UL) >> 30;
    }
    _Output_phase[0] |= (input_array[8] & 0xffUL) << 2;
    _Output_phase[1] |= ((input_array[8] & 0xff00UL) >> 8) << 2;
    _Output_phase[2] |= ((input_array[8] & 0xff0000UL) >> 16) << 2;
    _Output_phase[3] |= ((input_array[8] & 0xff000000UL) >> 24) << 2;
    _Output_phase[4] |= (input_array[9] & 0xffUL) << 2;
    _Output_phase[5] |= ((input_array[9] & 0xff00UL) >> 8) << 2;
    _Output_phase[6] |= ((input_array[9] & 0xff0000UL) >> 16) << 2;
    _Output_phase[7] |= ((input_array[9] & 0xff000000UL) >> 24) << 2;

    for (int k = 0; k < QUAD_COUNT; k++) {
      _Pads_driving_strength[k] = (input_array[10] >> (k * 4)) & 0xfUL;
      _Cs_Activated_Delay[k] = (input_array[11] >> (k * 4)) & 0xfUL;
    }
    _Clock_driving_strength = input_array[12] & 1UL;
    _Debug_select = (input_array[12] >> 1) & 0x3UL;
    _Reserved = (input_array[12] >> 3) & 0x1FUL;

    for (int k = 0; k < QUAD_COUNT; k++) {
        if (OE[k] != _OE[k]) {
          printf("Error! OE[%d] mismatch expected 0x%x but received 0x%x\n", k, OE[k], _OE[k]);
          passed = false;
          break;
        } else if (Mode[k] != _Mode[k]) {
          printf("Error! Mode[%d] mismatch expected 0x%x but received 0x%x\n", k, Mode[k], _Mode[k]);
          passed = false;
          break;
        } else if (SPI_clkInv[k] != _SPI_clkInv[k]) {
          printf("Error! SPI_clkInv[%d] mismatch expected 0x%x but received 0x%x\n", k, SPI_clkInv[k], _SPI_clkInv[k]);
          passed = false;
          break;
        } else if (Byte_num[k] != _Byte_num[k]) {
          printf("Error! Byte_num[%d] mismatch expected 0x%x but received 0x%x\n", k, Byte_num[k], _Byte_num[k]);
          passed = false;
          break;
        } else if (Cs_Active_Level[k] != _Cs_Active_Level[k]) {
          printf("Error! Cs_Active_Level[%d] mismatch expected 0x%x but received 0x%x\n", k, Cs_Active_Level[k], _Cs_Active_Level[k]);
          passed = false;
          break;
        } else if (SPI_clkDiv[k] != _SPI_clkDiv[k]) {
          printf("Error! SPI_clkDiv[%d] mismatch expected 0x%x but received 0x%x\n", k, SPI_clkDiv[k], _SPI_clkDiv[k]);
          passed = false;
          break;
        } else if (Input_phase[k] != _Input_phase[k]) {
          printf("Error! Input_phase[%d] mismatch expected 0x%x but received 0x%x\n", k, Input_phase[k], _Input_phase[k]);
          passed = false;
          break;
        } else if (Output_phase[k] != _Output_phase[k]) {
          printf("Error! Output_phase[%d] mismatch expected 0x%x but received 0x%x\n", k, Output_phase[k], _Output_phase[k]);
          passed = false;
          break;
        } else if (Pads_driving_strength[k] != _Pads_driving_strength[k]) {
          printf("Error! Pads_driving_strength[%d] mismatch expected 0x%x but received 0x%x\n", k, Pads_driving_strength[k], _Pads_driving_strength[k]);
          passed = false;
          break;
        } else if (Cs_Activated_Delay[k] != _Cs_Activated_Delay[k]) {
          printf("Error! Cs_Activated_Delay[%d] mismatch expected 0x%x but received 0x%x\n", k, Cs_Activated_Delay[k], _Cs_Activated_Delay[k]);
          passed = false;
          break;
        }
    }
    
    if (Clock_driving_strength != _Clock_driving_strength) {
      printf("Error! Clock_driving_strength mismatch expected 0x%x but received 0x%x\n", Clock_driving_strength, _Clock_driving_strength);
      passed = false;
    } else if (Debug_select != _Debug_select) {
      printf("Error! Debug_select mismatch expected 0x%x but received 0x%x\n", Debug_select, _Debug_select);
      passed = false;
    } else if (Reserved != _Reserved) {
      printf("Error! Reserved mismatch expected 0x%x but received 0x%x\n", Reserved, _Reserved);
      passed = false;
    }

    if (passed) {
      if (finish_on_passed) {
        TestPassed;
        sim_exit(0);
      } else {
        printf("Info: Loaded Params Blessed!\n");
      }
    } else {
        TestFailed;
        sim_exit(1);
    }
}

extern "C" void none_checker_interface() {
    TestPassed;
    sim_exit(0);
}

