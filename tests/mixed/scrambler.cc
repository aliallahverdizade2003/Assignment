#include "scrambler.hh"
#include "log.hh"

#include <iostream>

Scrambler::Scrambler() {}

Scrambler::~Scrambler() {}

uint32_t Scrambler::Encode(uint16_t input, uint32_t cnt, bool reset_acc_dis) {
  uint32_t rev_input = BitReverse(last_dataIn, 16);
  uint8_t rndOut = Scramble(cnt & kScrambleMask);
  uint32_t refBitOut = RefBit(cnt & kRefbitMask);
  uint32_t scrambled = rev_input ^ ((static_cast<uint32_t>(rndOut) << 8) | rndOut);
  uint32_t scramble_rev = BitReverse(scrambled, 16);

  uint32_t permuteOut_pos = Permute(scramble_rev, 0, (cnt >> 1) & kPermuteMask);
  uint32_t permuteOut_neg = Permute(scramble_rev, 1, (cnt >> 1) & kPermuteMask);

  uint32_t permuteOut_pos_rev = BitReverse(permuteOut_pos, 17);
  uint32_t permuteOut_neg_rev = BitReverse(permuteOut_neg, 17);

  uint32_t pos_first = permuteOut_pos_rev & 0x1FF;
  uint32_t pos_second = (permuteOut_pos_rev & 0x1FE00) >> 9;

  uint32_t neg_first = permuteOut_neg_rev & 0x1FF;
  uint32_t neg_second = (permuteOut_neg_rev & 0x1FE00) >> 9;

  uint32_t dataOut = (refBitOut<<10) | (1<<19) | (pos_first<<1) | (pos_second<<11);
  uint32_t dataOut_neg = (refBitOut<<10) | (1<<19) | (neg_first<<1) | (neg_second<<11);

  VLOG(4, "Encoder: cnt = %d, l_data = %04x, rev_input = %04x,", cnt, last_dataIn, rev_input);
  VLOG(4, " rndOut = %02x, refBitOut = %d, scrambled = %04x,", rndOut, refBitOut, scrambled);
  VLOG(4, " scramble_rev = %04x, permuteOut_pos = %04x, permuteOut_neg = %04x\n", scramble_rev, permuteOut_pos, permuteOut_neg);
  VLOG(4, "Encoder: dataOut = %05x, dataOut_neg = %05x, input = %d\n", dataOut, dataOut_neg, input);
  VLOG(4, "Encoder: last_dataOut = %05x, last_dataOut_neg = %05x\n", last_dataOut, last_dataOut_neg);

  int newWordDisp = Disparity(dataOut, 20);
  bool same_sign = ((last_newWordDisp >= 0) && (last_acc_disparity >= 0))
    | ((last_newWordDisp < 0) && (last_acc_disparity < 0));
  VLOG(4, "Encoder: last_newWordDisp = %d, ", last_newWordDisp);
  if(reset_acc_dis) {
    if(same_sign) {
      acc_disparity += Disparity(last_dataOut_neg, 20);
      rateAdapterdataIn = last_dataOut_neg;
    } else {
      acc_disparity += Disparity(last_dataOut, 20);
      rateAdapterdataIn = last_dataOut;
    }
  }

  VLOG(4, "last_acc_disparity = %d, rateAdapterdataIn = %05x\n", last_acc_disparity, rateAdapterdataIn);

  // register stages
  last_dataIn = input;
  last_dataOut = dataOut;
  last_dataOut_neg = dataOut_neg;
  last_newWordDisp = newWordDisp;
  last_acc_disparity = acc_disparity;
  uint32_t tmp_rateAdapterdataIn = last_rateAdapterdataIn;
  last_rateAdapterdataIn = rateAdapterdataIn;

  return tmp_rateAdapterdataIn;
}

uint16_t Scrambler::Decode(uint32_t input, uint32_t cnt) {
  uint8_t rndOut = Scramble(cnt);
  uint32_t selectedData17b = ((input & 0x3FE) >> 1) | ((input & 0x7f800) >> 2);
  uint32_t selectedData17b_rev = BitReverse(selectedData17b, 17);
  uint32_t selectedData16b = PermuteRec(selectedData17b_rev, (cnt >> 1) & kPermuteMask);
  uint32_t scramble = BitReverse(selectedData16b & 0xFF, 8) ^ rndOut
    | ((BitReverse((selectedData16b & 0xFF00) >> 8, 8) ^ rndOut) << 8);
  uint32_t dataOut_i = BitReverse(scramble, 16);

  VLOG(3, "**: rndOut= %02x, selectedData17b = %05x, selectedData17b_rev = %05x, selectedData16b = %04x, scramble = %04x\n",
    rndOut, selectedData17b, selectedData17b_rev, selectedData16b, scramble);

  return dataOut_i;
}

uint32_t Scrambler::BitReverse(uint32_t input, uint32_t n_bits) {
  uint32_t ans = 0;
  for(uint32_t i = 0; i < n_bits; i++) {
    if(input & (1 << (n_bits - i - 1))) {
      ans |= (1 << i);
    }
  }
  return ans;
}

uint8_t Scrambler::Scramble(uint16_t cnt) {
  uint8_t res = 0;
  switch(cnt) {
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

uint32_t Scrambler::Permute(uint32_t input, uint32_t negate, uint32_t cnt) {
  uint32_t ans = 0;
  switch (cnt) {
    case 0x0U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 12-1);
      if(negate)                     SetBit(ans, 4-1);
      break;
    case 0x1U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 17-1);
      if(negate)                     SetBit(ans, 13-1);
      break;
    case 0x2U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 16-1);
      if(negate)                     SetBit(ans, 12-1);
      break;
    case 0x3U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 14-1);
      if(negate)                     SetBit(ans, 10-1);
      break;
    case 0x4U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 12-1);
      if(negate)                     SetBit(ans, 8-1);
      break;
    case 0x5U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 9-1);
      if(negate)                     SetBit(ans, 5-1);
      break;
    case 0x6U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 8-1);
      if(negate)                     SetBit(ans, 4-1);
      break;
    case 0x7U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 6-1);
      if(negate)                     SetBit(ans, 2-1);
      break;
    case 0x8U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 4-1);
      if(negate)                     SetBit(ans, 17-1);
      break;
    case 0x9U:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 1-1);
      if(negate)                     SetBit(ans, 9-1);
      break;
    case 0xAU:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 17-1);
      if(negate)                     SetBit(ans, 8-1);
      break;
    case 0xBU:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 15-1);
      if(negate)                     SetBit(ans, 6-1);
      break;
    case 0xCU:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 13-1);
      if(negate)                     SetBit(ans, 4-1);
      break;
    case 0xDU:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 17-1);
      if(negate)                     SetBit(ans, 9-1);
      break;
    case 0xEU:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 6-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 14-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 16-1);
      if(negate)                     SetBit(ans, 8-1);
      break;
    case 0xFU:
      if(GetBit(input, 0 ) ^ negate) SetBit(ans, 15-1);
      if(GetBit(input, 1 ) ^ negate) SetBit(ans, 16-1);
      if(GetBit(input, 2 ) ^ negate) SetBit(ans, 17-1);
      if(GetBit(input, 3 ) ^ negate) SetBit(ans, 1-1);
      if(GetBit(input, 4 ) ^ negate) SetBit(ans, 2-1);
      if(GetBit(input, 5 ) ^ negate) SetBit(ans, 3-1);
      if(GetBit(input, 6 ) ^ negate) SetBit(ans, 4-1);
      if(GetBit(input, 7 ) ^ negate) SetBit(ans, 5-1);
      if(GetBit(input, 8 ) ^ negate) SetBit(ans, 7-1);
      if(GetBit(input, 9 ) ^ negate) SetBit(ans, 8-1);
      if(GetBit(input, 10) ^ negate) SetBit(ans, 9-1);
      if(GetBit(input, 11) ^ negate) SetBit(ans, 10-1);
      if(GetBit(input, 12) ^ negate) SetBit(ans, 11-1);
      if(GetBit(input, 13) ^ negate) SetBit(ans, 12-1);
      if(GetBit(input, 14) ^ negate) SetBit(ans, 13-1);
      if(GetBit(input, 15) ^ negate) SetBit(ans, 14-1);
      if(negate)                     SetBit(ans, 6-1);
      break;
    default:
      printf("Error: wrong cntr in permutation!\n");
      break;
  }
  return ans;
}

uint32_t Scrambler::PermuteRec(uint32_t input, uint32_t cnt) {
  uint32_t ans = 0;
  uint32_t negate = 0;
  switch (cnt) {
    case 0x0U:
      if(GetBit(input, 4-1))  negate = 1;
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 1-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 2-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 8-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 10-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 11-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 12-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x1U:
      if(GetBit(input, 13-1))  negate = 1;
      if(GetBit(input, 9-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 10-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 2-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 11-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 12-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 14-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 15-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 8-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x2U:
      if(GetBit(input, 12-1))  negate = 1;
      if(GetBit(input, 8-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 9-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 10-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 2-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 13-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 14-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 7-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x3U:
      if(GetBit(input, 10-1))  negate = 1;
      if(GetBit(input, 6-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 7-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 8-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 17-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 1-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 2-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 12-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 5-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x4U:
      if(GetBit(input, 8-1))  negate = 1;
      if(GetBit(input, 4-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 5-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 6-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 15-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 16-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 17-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 1-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 10-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 2-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 11-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 3-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 12-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x5U:
      if(GetBit(input, 5-1))  negate = 1;
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 10-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 2-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 11-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 3-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 12-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 13-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 14-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 15-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 16-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 8-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 9-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x6U:
      if(GetBit(input, 4-1))  negate = 1;
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 9-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 10-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 2-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 12-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 13-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 14-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 15-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 7-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 8-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x7U:
      if(GetBit(input, 2-1))  negate = 1;
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 7-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 8-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 1-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 10-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 12-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 13-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 5-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 6-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x8U:
      if(GetBit(input, 17-1))  negate = 1;
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 5-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 6-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 16-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 8-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 1-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 10-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 2-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 3-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 12-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 4-1) ^ negate) SetBit(ans, 15);
      break;
    case 0x9U:
      if(GetBit(input, 9-1))  negate = 1;
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 12-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 10-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 8-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 3-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 2-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 15);
      break;
    case 0xAU:
      if(GetBit(input, 8-1))  negate = 1;
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 12-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 10-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 2-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 15);
      break;
    case 0xBU:
      if(GetBit(input, 6-1))  negate = 1;
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 12-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 11-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 10-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 8-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 2-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 1-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 15);
      break;
    case 0xCU:
      if(GetBit(input, 4-1))  negate = 1;
      if(GetBit(input, 12-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 11-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 10-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 9-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 8-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 2-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 1-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 17-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 16-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 15);
      break;
    case 0xDU:
      if(GetBit(input, 9-1))  negate = 1;
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 2-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 3-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 4-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 5-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 8-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 10-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 12-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 13-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 14-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 15);
      break;
    case 0xEU:
      if(GetBit(input, 8-1))  negate = 1;
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 2-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 3-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 4-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 6-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 10-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 12-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 13-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 15);
      break;
    case 0xFU:
      if(GetBit(input, 6-1))  negate = 1;
      if(GetBit(input, 15-1) ^ negate) SetBit(ans, 0);
      if(GetBit(input, 16-1) ^ negate) SetBit(ans, 1);
      if(GetBit(input, 17-1) ^ negate) SetBit(ans, 2);
      if(GetBit(input, 1-1) ^ negate) SetBit(ans, 3);
      if(GetBit(input, 2-1) ^ negate) SetBit(ans, 4);
      if(GetBit(input, 3-1 ) ^ negate) SetBit(ans, 5);
      if(GetBit(input, 4-1 ) ^ negate) SetBit(ans, 6);
      if(GetBit(input, 5-1 ) ^ negate) SetBit(ans, 7);
      if(GetBit(input, 7-1 ) ^ negate) SetBit(ans, 8);
      if(GetBit(input, 8-1 ) ^ negate) SetBit(ans, 9);
      if(GetBit(input, 9-1 ) ^ negate) SetBit(ans, 10);
      if(GetBit(input, 10-1 ) ^ negate) SetBit(ans, 11);
      if(GetBit(input, 11-1 ) ^ negate) SetBit(ans, 12);
      if(GetBit(input, 12-1) ^ negate) SetBit(ans, 13);
      if(GetBit(input, 13-1) ^ negate) SetBit(ans, 14);
      if(GetBit(input, 14-1) ^ negate) SetBit(ans, 15);
      break;
    default:
      printf("Error: wrong cntr in permutation rec!\n");
      break;
  }
  return ans;
}

uint32_t Scrambler::RefBit(uint32_t cnt) {
  if((cnt < 54) || (cnt >= 58)) {
    return (cnt & 0x01) ? 0 : 1;
  } else {
    return (cnt < 56) ? 0 : 1;
  }
}

int Scrambler::Disparity(uint32_t input, uint32_t n_bits) {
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

uint32_t Scrambler::GetBit(uint32_t input, uint32_t n) {
  return (input >> n) & 0x01;
}

void Scrambler::SetBit(uint32_t& input, uint32_t n) {
  input |= (1 << n);
}
