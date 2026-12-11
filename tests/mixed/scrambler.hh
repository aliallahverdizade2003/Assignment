#ifndef SCRAMBLER_HH
#define SCRAMBLER_HH

#include <cstdint>
#include <utility>

class Scrambler {
  public:
    explicit Scrambler();
    ~Scrambler();

    uint32_t Encode(uint16_t input, uint32_t cnt, bool reset_acc_dis);
    uint16_t Decode(uint32_t input, uint32_t cnt);

    uint32_t BitReverse(uint32_t input, uint32_t n_bits);

  private:
    uint8_t Scramble(uint16_t cnt);
    uint32_t Permute(uint32_t input, uint32_t negate, uint32_t cnt);
    uint32_t PermuteRec(uint32_t input, uint32_t cnt);
    uint32_t RefBit(uint32_t cnt);
    int Disparity(uint32_t input, uint32_t n_bits);

    uint32_t GetBit(uint32_t input, uint32_t n);
    void SetBit(uint32_t& input, uint32_t n);

  private:
    const uint32_t kScrambleMask = ((1<<7)-1);
    const uint32_t kRefbitMask = ((1<<7)-1);
    const uint32_t kPermuteMask = ((1<<4)-1);
    int acc_disparity{};

    uint32_t last_dataOut{};
    uint32_t last_dataOut_neg{};
    uint16_t last_dataIn{};
    uint32_t last_rateAdapterdataIn{};
    int last_newWordDisp{};
    int last_acc_disparity{};

    uint32_t rateAdapterdataIn{};
    
};

#endif // SCRAMBLER_HH
