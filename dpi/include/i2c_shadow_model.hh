#ifndef I2C_SHADOW_MODEL_HH
#define I2C_SHADOW_MODEL_HH
#include <stdint.h>

class I2cShadowModel {
  public:
    explicit I2cShadowModel();
    ~I2cShadowModel();

    void Interface(const int* input_array);
    bool StartConditionDetect();
    bool StopConditionDetect();
    void FindingAddress();
    void CheckReadWrite();
    bool GotAck();
    void DeviceAddress();
    void CheckingDeviceAddress();
    void WordAddress();
    void CheckingWordAddress();
    void ReadData();
    void CheckingReadData();
    void check_repeated_start_after_ack();
    void CheckingReleaseSDA();
    void certain_read_write ();
    void Counter();
    void CheckCounter ();
    void CheckingReset();
    void CheckingTimeout();

  private:
    void CheckStableSdaWhileSclIsHigh();
    void SampleSda();
    void ClearSdaSamples();


  private:
    I2cShadowModel(const I2cShadowModel&);
    const I2cShadowModel& operator =(const I2cShadowModel&);
    uint8_t dev_address=0x50;
    uint8_t word_address=0x00;
    int sda=1;
    int scl=1;
    uint64_t sda_one_samples=0;
    uint64_t sda_zero_samples=0;
    bool sda_sampling_active=false;
    bool sampled_bit_valid=false;
    int sampled_sda=1;
    int reset;
    //in reading mode wr=1 and in writing mode wr=0
    int WR ;
    int init_state=0;
    int devaddr_counter=0;
    int wordaddr_counter=0;
    int ack_counter=0;
    int data_counter=0;
    int start_counter=0;
    int stop_counter=0;
    int wr_counter=0;
    int reset_counter=0;
    uint8_t data=0;
    int bit=8;
    bool dummy_write=false;
    int prev_sda=1;
    int prev_scl=1;
    int prev_reset=0;
    bool find_addr=false;
    int timeout_conunter=0;
    int timeout_time=16382;
    enum shadow_model_state{
      waiting_StartCondition,
      finding_address,
      waiting_StopCondition,
      checking_device_address,
      checking_between_devaddr_wordaddr,
      checking_word_address,
      repeated_start,
      reading_data,
      waiting_reset
    };
    shadow_model_state shadow_state = waiting_StartCondition;
    enum middle_shadow_state{
      detect_scl_negedge,
      release_sda,
      hold_sda,
      next_transaction,
      release_scl,
      start_condition
    };
    middle_shadow_state middle_state=detect_scl_negedge;

    int num_byte = 0;
    uint16_t calculate_sum = 0;
    uint16_t check_sum = 0;

    bool read_again = true;
    
};

#endif // I2C_SHADOW_MODEL_HH
