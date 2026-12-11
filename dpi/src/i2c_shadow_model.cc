#include "i2c_shadow_model.hh"
//#include "i2c_test.cc"
#include "log.hh"

#define DEBUG
//#undef DEBUG

// tbench functions
extern "C" void sim_exit(int code);

I2cShadowModel::I2cShadowModel() {}

I2cShadowModel::~I2cShadowModel() {}

void I2cShadowModel::ClearSdaSamples() {
  sda_one_samples=0;
  sda_zero_samples=0;
  sda_sampling_active=false;
}

void I2cShadowModel::SampleSda() {
  sampled_bit_valid=false;

  if ((prev_scl==0) && (scl==1)) {
    ClearSdaSamples();
    sda_sampling_active=true;
  }

  if (scl==1) {
    if (sda_sampling_active) {
      if (sda==1)
        sda_one_samples+=1;
      else
        sda_zero_samples+=1;
    }
  }
  else {
    if ((prev_scl==1) && sda_sampling_active) {
      sampled_sda=(sda_one_samples > sda_zero_samples) ? 1 : 0;
      VLOG(0,
       "I2C shadow oversampler: sda_one_samples=%d, sda_zero_samples=%d, sampled_sda=%d\n",
       sda_one_samples, sda_zero_samples, sampled_sda);
      sampled_bit_valid=true;
    }
    ClearSdaSamples();
  }
}

bool I2cShadowModel::StartConditionDetect () {
  if ((scl==1) && (prev_sda==1) && (sda==0)) {
    ClearSdaSamples();
    VLOG(0, "start bit is recived\n" );
    return true ;
  }
  return false ;
}

bool I2cShadowModel::StopConditionDetect () {
  if ((scl==1) && (prev_sda==0) && (sda==1)) {
    ClearSdaSamples();
    VLOG(0, "stop bit is recived\n" );
    return true ;
  }
  return false ;
  
}

bool I2cShadowModel::GotAck () {
  if (sampled_sda==0) {
    VLOG(0 , "Ack is received\n")
    return true ;
  }
  else {
    VLOG(0 , "Ack is not recieved\n")
    return false ;
  }
}


void I2cShadowModel::DeviceAddress() {
  if (sampled_sda != ((dev_address>>(bit-2))& 0x01)) {
    VLOG(0,"device address in %d bit sda signal is not like sda signal: expected dev_address is %x\n",(bit-2), dev_address) ;
    TestFailed;
    sim_exit(1);
  }
}

void I2cShadowModel::FindingAddress(){
  if(sampled_bit_valid){
    if(bit>1){
      DeviceAddress();
      devaddr_counter+=1;
      bit-=1;
    }
    else if(bit==1) {
      VLOG(0,"device address is correct\n")
      certain_read_write() ;
      wr_counter+=1;
      bit-=1;
    }
    else if(bit==0){
      shadow_state=waiting_StopCondition;
      bit=8;
      if(GotAck()){
        find_addr=true;
        ack_counter+=1;
        VLOG(0,"device address is founded\n")
      }
      else {
        find_addr=false;
        dev_address += 0x01;
        VLOG(0,"device address is not founded\n")
      }
    }
  }
}

void I2cShadowModel::CheckingDeviceAddress(){
  if (sampled_bit_valid){
    if(bit>1){
      DeviceAddress();
      devaddr_counter+=1;
      bit-=1;
    }
    else if(bit==1) {
      VLOG(0,"device address is correct\n")
      certain_read_write() ;
      wr_counter+=1;
      bit-=1;
    }
    else if(bit==0){
      bit=8;
      if(GotAck()){
        VLOG(0,"device address is loaded and ready to check word address\n");
        ack_counter+=1;
        shadow_state=checking_between_devaddr_wordaddr;
        middle_state=release_sda;
        if((dummy_write==true)&(WR==1)){
          shadow_state=reading_data;
        }
      }
      else{
        VLOG(0,"device address not found\n");
        TestFailed;
        sim_exit(1);
      }

    }
  }
}

void I2cShadowModel::WordAddress() {
  if (sampled_sda != ((word_address>>(bit-1))& 0x01)) {
    VLOG(0,"word address in %d bit sda signal is not like sda signal\n",bit) ;
    TestFailed;
    sim_exit(1);
  }
}


void I2cShadowModel::CheckingWordAddress(){
  if (sampled_bit_valid){
    if(bit>0){
      WordAddress();
      wordaddr_counter+=1;
      bit-=1;
    }
    else if(bit==0) {
      VLOG(0,"word address is correct\n")
      bit=8;
      if(GotAck()){
        VLOG(0,"word address is loaded\n");
        ack_counter+=1;
        shadow_state=repeated_start;
        middle_state=release_sda;
      }
      else {
        VLOG(0,"can not set word address\n");
        TestFailed;
        sim_exit(1);
      }
    } 
  }
}

void I2cShadowModel::ReadData() {
  data =(data<<1)|(sampled_sda ? 0x01 : 0x00);
  if(bit==1){
    VLOG(0,"data capture is : 0x%02X\n",unsigned(data));
    num_byte++;
    if (num_byte <= 50) {
      calculate_sum += (0x00ff & data);
    } else if (num_byte == 51) {
      check_sum = (check_sum & 0xff00) | data;
    } else if (num_byte == 52) {
      check_sum = (check_sum & 0x00ff) | (data << 8);
      if (calculate_sum != check_sum) {
        VLOG(0,"check_sum and calculate_sum are not equal\n");
      } else {
        read_again = false;
      }
    }
  }
}

void I2cShadowModel::CheckingReadData(){
  if (sampled_bit_valid){
    if (bit>0){ 
      ReadData() ;
      bit-=1;
    }
    else if(bit==0){
      data_counter+=1;
      if(GotAck()){
        ack_counter+=1;
        bit=8;
      }
      else{
        VLOG(0,"waiting for stop condition\n");
        shadow_state=waiting_StopCondition;
      }
    }
  }
}

void I2cShadowModel::certain_read_write() {
  WR=sampled_sda;
  if (WR==1) {
    VLOG (0 , "we are in reading mode\n") ;
  }
  else {
    VLOG (0 , "we are in writing mode\n") ;
  }
}


void I2cShadowModel::check_repeated_start_after_ack()
{

  if(middle_state==start_condition) {
    if (StartConditionDetect()) {
      start_counter+=1;
      VLOG(0, "start condition detected and ready for next transaction\n");
      middle_state=detect_scl_negedge ;
      dummy_write=true;
      shadow_state=checking_device_address;
    } 
  }


  if(middle_state==release_scl) {
    if (scl==1) {
      VLOG(0, "scl released and ready for start condition\n");
      middle_state=start_condition;
    } 
  }

  if (middle_state==release_sda) {
    if (sda == 1) {
      VLOG(0,"sda is released\n");
      middle_state=release_scl;
    } 
    else {
      VLOG(0, "SDA was not released right after SCL fall\n");
      TestFailed;
      sim_exit(1);
    }
  }

  if (middle_state==detect_scl_negedge) {
    if ((prev_scl==1) && (scl==0)) {
      VLOG(0,"scl negedge is detemined\n");
      middle_state=release_sda;
    }
  }
    
}

void I2cShadowModel::CheckingReleaseSDA() {
  if (middle_state==next_transaction) {
    if (scl == 1) {
      VLOG(0, "next transaction is started\n");
      middle_state=detect_scl_negedge;
      shadow_state=checking_word_address;
    } 

    else if (sda != 0) {
      VLOG(0, "next transaction is started\n");
      middle_state=detect_scl_negedge;
      shadow_state=checking_word_address;
    }
    
  }

  if(middle_state==hold_sda) {
    if (scl==1) {
      VLOG(0, "next transaction is started\n");
      middle_state=detect_scl_negedge;
      shadow_state=checking_word_address;
    } 
    else {
        if ((prev_sda == 1) && (sda == 0)) {
            middle_state=next_transaction;
            VLOG(0, "sda hold\n");
        }
    }
  }

  if (middle_state == release_sda) {
      if (sda == 1) {
        VLOG(0,"sda is released\n");
        middle_state = hold_sda;
      } 
      else {
        VLOG(0, "waiting for SDA released after SCL fall\n");
      }
  }

  if (middle_state == detect_scl_negedge) {
    if ((prev_scl == 1) && (scl == 0)) {
      VLOG(0,"scl negedge is detemined\n")
      middle_state = release_sda;
    }
  }
}

void I2cShadowModel::CheckingReset(){
  if((prev_reset==0)&(reset==1)){
    VLOG(0,"reset is high\n");
    reset_counter+=1;
  }
  if((prev_reset==1)&(reset==0)){
    TestFailed;
    sim_exit(1);
  }
}

void I2cShadowModel::CheckingTimeout(){
  timeout_conunter+=1;
  if(timeout_conunter == timeout_time){
    if(reset!=0){
      VLOG(0,"reset should be high\n");
      TestFailed;
      sim_exit(1);
    }
    else {
      VLOG(0,"timeout\n");
    }
  }
}

void I2cShadowModel::Counter (){
    VLOG(0,"devaddr_counter = %d\n",devaddr_counter);
    VLOG(0,"wordaddr_counter = %d\n",wordaddr_counter);
    VLOG(0,"ack_counter = %d\n",ack_counter);
    VLOG(0,"data_counter = %d\n",data_counter);
    VLOG(0,"start_counter = %d\n",start_counter);
    VLOG(0,"stop_counter = %d\n",stop_counter);
    VLOG(0,"wr_counter = %d\n",wr_counter);
    VLOG(0,"reset_counter = %d\n",reset_counter);
}

void I2cShadowModel::Interface(const int* input_array) {
  scl=input_array[0] & 0x01;
  sda=(input_array[0] >> 1) & 0x01;
  reset = (input_array[0] >> 2) & 0x01;
  int state = input_array[1] & 0xff;

  SampleSda();
  CheckingTimeout();
  
  if(shadow_state==reading_data){
    CheckingReadData();
  }

  if(shadow_state==repeated_start) {
    check_repeated_start_after_ack();
  }

  if(shadow_state==checking_between_devaddr_wordaddr) {
    CheckingReleaseSDA();
  }

  if(shadow_state==checking_word_address){
    CheckingWordAddress();
  }

  if(shadow_state==checking_device_address) {
    CheckingDeviceAddress();
  }

  if(shadow_state==waiting_reset) {
    CheckingReset();
  }

  if(shadow_state==waiting_StopCondition) {
    if(StopConditionDetect()) {
      stop_counter+=1;
      if (!read_again) {
        shadow_state = waiting_reset;
      } else {
        shadow_state = waiting_StartCondition;
      }
    }
  }

  if(shadow_state==finding_address){
    FindingAddress();
  }
  
  if(shadow_state==waiting_StartCondition) {
    if (StartConditionDetect()){
      start_counter+=1;
      if(find_addr)
        shadow_state=checking_device_address;
      else{
        shadow_state=finding_address;
      }
    }
  }

  prev_sda=sda;
  prev_scl=scl;
  prev_reset=reset;
}



