module i2c_hw_core (
// --------------------------------------------------------------------------
// Port Definitions
// --------------------------------------------------------------------------
  input  wire        clk,
  input  wire        reset_n,

  input  wire [9:0]  baud_div,
  input  wire [7:0]  tx_data,
  output wire [7:0]  rx_data,

  // STATUS
  input  wire        clear_ack,
  input  wire        clear_tx_overrun,
  input  wire        clear_rx_overrun,
  input  wire        clear_tx_interrupt,
  input  wire        clear_rx_interrupt,
  input  wire        clear_stop_bit_error,

  output wire        ack,
  output wire        tx_overrun,
  output wire        rx_overrun,
  output wire        tx_interrupt,
  output wire        rx_interrupt,
  output wire        ready,
  output wire        rxbuf_sample,
  output wire        stop_bit_error,
  output wire        busy,

  // CONTROL
  input  wire        select,
  input  wire        tx_rx_n,  // if high tx enable else rx enable
  input  wire        interrupt_en,
  input  wire        master_slave_n,
  input  wire        baud_updated,
  input  wire        data_updated,
  input  wire        rx_data_read,
  input  wire        hold_line_rx_mode,
  input  wire        hold_line_release_n,
  input  wire        receive_mode_ack,

  // WIRE LINES
  input  wire        scl_in,     // Serial clock in
  input  wire        sda_in,     // Serial data in
  output wire        scl_out_n,   // Serial clock out
  output wire        sda_out_n);  // Serial data out

// I2C state machine
localparam IDLE           = 4'h0;
localparam WAIT_FOR_TICK  = 4'h1;
localparam START          = 4'h2;
localparam BIT_7          = 4'h3;
localparam BIT_6          = 4'h4;
localparam BIT_5          = 4'h5;
localparam BIT_4          = 4'h6;
localparam BIT_3          = 4'h7;
localparam BIT_2          = 4'h8;
localparam BIT_1          = 4'h9;
localparam BIT_0          = 4'hA;
localparam ACK            = 4'hB;
localparam STOP           = 4'hC;

localparam SCL_IDLE       = 2'd0;
localparam SCL_LOW_1      = 2'd1;
localparam SCL_HIGH       = 2'd2;
localparam SCL_LOW_2      = 2'd3;

// Internal signals
  // Baud div
reg     [9:0] reg_baud_cntr_i; // baud rate divider counter i (integer)
wire    [9:0] nxt_baud_cntr_i;
reg           reg_baud_tick;   // Register baud rate tick (16 times of baud rate)
wire          reload_i;        // baud rate divider counter i reload
wire          baud_div_en;     // enable baud rate counter

  // Status
reg           reg_ack;         // Transmit ack status (won't set on rx)
wire          nxt_req_ack;     // Transmit ack status (won't set on rx)
wire          update_reg_ack;  // Update ack register flag
reg           update_reg_ack_p1;
reg           update_reg_ack_p2;
reg           reg_rx_overrun;  // Receive overrun status register
wire          tmp_rx_overrun;      // Receive overrun detection
reg           reg_tx_overrun;  // Transmit overrun status register
wire          tmp_tx_overrun;      // Transmit overrun detection
wire          nxt_rx_overrun;  // next state for reg_rx_overrun
wire          nxt_tx_overrun;  // next state for reg_tx_overrun
reg           reg_ready;
wire          update_ready;
wire          nxt_ready;
reg           reg_busy;
reg           shifted_ready;
wire          pulse_ready;
wire          update_busy;

  // Interrupt
reg           reg_tx_interrupt;
reg           reg_rx_interrupt;

  // Output
wire          nxt_sdaout;
reg           reg_sdaout;

  // State Machine
reg     [3:0] reg_state;    // Transmit FSM state
reg     [3:0] nxt_state;
wire          state_update;
wire          state_inc; // Bit pulse

  // Transmit
reg     [7:0] tx_reversed_data;
reg     [7:0] tx_shift_buf;      // Transmit shift register
wire    [7:0] nxt_tx_shift_buf;  // next state    for tx_shift_buf
wire          tx_buf_ctrl_shift; // shift control for tx_shift_buf
wire          tx_buf_ctrl_load;  // load  control for tx_shift_buf
reg           tx_buf_full;  // TX Buffer full
wire          tx_buf_clear; // Clear buffer full status when data is load into TX shift register
wire          tx_enable;
wire          end_of_tx;
wire          last_tx_state;

  // Receive
wire          rx_state_inc;
reg           rx_sync_in;  // CDC
reg           rx_shift_in; // Shift Register Input
reg     [9:0] rx_one_samples;
reg     [9:0] rx_zero_samples;
wire    [9:0] nxt_rx_one_samples;
wire    [9:0] nxt_rx_zero_samples;
wire          rx_vote_enable;
wire          rx_majority;
wire          rx_sampled_bit;
reg     [6:0] rx_shift_buf;// Receiver shift data register
wire    [6:0] nxt_rx_shift_buf;
reg           rx_buf_full;  // Receive buffer full status
wire          nxt_rx_buf_full;
wire    [7:0] nxt_rx_buf;
wire          nxt_rx_ack_state;
reg           rx_ack_state;
wire          rx_enable;
wire          start_condition;


  // SCL Generator
reg     [1:0] reg_scl_state;
reg     [1:0] nxt_scl_state;
wire          update_scl_state;
// pragma coverage off
reg     [9:0] scl_cntr;
wire    [9:0] nxt_scl_cntr;
// pragma coverage on
wire          clear_scl_cntr;
wire          scl_cntr_window;
wire          load_scl_cntr;
reg           nxt_sclout;
reg           reg_sclout;
wire          timer_full;
wire          timer_half;
wire   [10:0] scl_period;
wire    [9:0] scl_high_cycles;
wire    [9:0] scl_low_cycles;

  // Stop Bit Detector
reg           previous_sda;
reg           reg_stop_bit_error;
wire          stop_condition;

  // Start Bit Detector
reg           reg_line_holded;

// Start of main code

// Status register ack
  assign update_reg_ack = (reg_state == ACK) & scl_in;
  assign nxt_req_ack = clear_ack ? 1'b0 : ~rx_sampled_bit;

  // Ack status
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n) begin
      reg_ack <= 1'b0;
      update_reg_ack_p1 <= 1'b0;
      update_reg_ack_p2 <= 1'b0;
    end else begin
      update_reg_ack_p2 <= update_reg_ack_p1;
      update_reg_ack_p1 <= update_reg_ack;
      if (update_reg_ack_p2 | clear_ack)
        reg_ack <= nxt_req_ack;
    end
  end

    // Status register overrun registers
  assign tmp_rx_overrun = rx_buf_full & rxbuf_sample & (~rx_data_read);
  assign tmp_tx_overrun = tx_buf_full & (~tx_buf_clear) & data_updated;


  assign nxt_rx_overrun = (reg_rx_overrun & (~clear_rx_overrun)) | tmp_rx_overrun;
  assign nxt_tx_overrun = (reg_tx_overrun & (~clear_tx_overrun)) | tmp_tx_overrun;

  // RX OverRun status
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_rx_overrun <= 1'b0;
    else if (tmp_rx_overrun | clear_rx_overrun)
      reg_rx_overrun <= nxt_rx_overrun;
  end

  // TX OverRun status
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_tx_overrun <= 1'b0;
    else if (tmp_tx_overrun | clear_tx_overrun)
      reg_tx_overrun <= nxt_tx_overrun;
  end

  assign update_ready = reg_baud_tick;
  assign nxt_ready    = (reg_state == ACK);

  // tx or rx Ready
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_ready <= 1'b0;
    else if (update_ready)
      reg_ready <= nxt_ready;
  end

  // Status register interrupt registers
  assign pulse_ready = (~reg_ready) & shifted_ready;

  // tx interrupt
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      shifted_ready <= 1'b0;
    else
      shifted_ready <= reg_ready;
  end

  // tx Interrupt
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_tx_interrupt <= 1'b0;
    else if (clear_tx_interrupt | pulse_ready)
      reg_tx_interrupt <= (tx_enable & pulse_ready & interrupt_en);
    else if ((~tx_enable) | (~interrupt_en))
      reg_tx_interrupt <= 1'b0;
  end

  // rx Interrupt
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_rx_interrupt <= 1'b0;
    else if (clear_rx_interrupt | pulse_ready)
      reg_rx_interrupt <= (rx_enable & pulse_ready & interrupt_en);
    else if ((~rx_enable) | (~interrupt_en))
      reg_rx_interrupt <= 1'b0;
  end

  assign update_busy = (reg_state > IDLE) && (reg_state < ACK);

  // busy
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_busy <= 1'b0;
    else begin
      if(pulse_ready)
        reg_busy <= 1'b0;
      else if(update_busy)
        reg_busy <= 1'b1;
    end
  end

  assign ack            = reg_ack;
  assign tx_overrun     = reg_tx_overrun;
  assign rx_overrun     = reg_rx_overrun;
  assign tx_interrupt   = (tx_enable & interrupt_en) ? reg_tx_interrupt : 1'b0;
  assign rx_interrupt   = (rx_enable & interrupt_en) ? reg_rx_interrupt : 1'b0;
  assign ready          = reg_ready;
  assign busy           = reg_busy;

// ----------------------- Baud rate generator -----------------------
  // baud rate counter is disabled if not rx nor tx modes are enable
  assign baud_div_en    = tx_enable | (rx_enable & (reg_state != IDLE));

  // when enabled then count to 0
  assign reload_i      = baud_div_en & (reg_baud_cntr_i == 10'd0);

  // Next state for Baud rate divider
  assign nxt_baud_cntr_i = (baud_updated | reload_i) ? baud_div :
                           (reg_baud_cntr_i - 10'd1);

  // Update at reload or decrement
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_baud_cntr_i   <= {10{1'b0}};
    else if (baud_updated | baud_div_en)
      reg_baud_cntr_i   <= nxt_baud_cntr_i;
    else if (!baud_div_en)
      reg_baud_cntr_i   <= baud_div;
  end

  // Generate Tick signal for external logic
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_baud_tick    <= 1'b0;
    else if (reload_i | reg_baud_tick)
      reg_baud_tick    <= reload_i;
  end

// ----------------------- Transmit -----------------------
  // Buffer full status
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      tx_buf_full     <= 1'b0;
    else if (data_updated | tx_buf_clear)
      tx_buf_full     <= data_updated;
  end

  // Increment state (except Idle(0) and Wait for Tick(1))
  assign state_inc   = reg_baud_tick;
          // state increment every cycle of high speed test mode is enabled
  // Clear buffer full status when data is load into shift register
  assign tx_buf_clear   = tx_enable & (((reg_state==IDLE) & tx_buf_full) |
                        ((reg_state==STOP) & tx_buf_full & state_inc));

  assign tx_enable      = select & tx_rx_n;
  assign rx_enable      = select & ~tx_rx_n;

  assign end_of_tx      = ~tx_buf_full & last_tx_state;
  assign last_tx_state  = (reg_state == STOP);

// reg_state machine
  // 0 = Idle, 1 =  Wait for Tick,
  // 2 = Start bit, 3 = D7 .... 10 = D0, 11 = Ack
  // 12 = Stop bit
  always @(*) begin
    case (reg_state)
      IDLE: begin
        nxt_state = (rx_enable & (~rx_shift_in & hold_line_rx_mode)) ? WAIT_FOR_TICK :
          ((tx_buf_full & tx_enable) ? WAIT_FOR_TICK : IDLE);  // New data is written to buffer
        end
      WAIT_FOR_TICK:  nxt_state = state_inc ? START : WAIT_FOR_TICK;
      START:          nxt_state = state_inc ? BIT_7 : START;
      BIT_7:          nxt_state = state_inc ? BIT_6 : BIT_7;
      BIT_6:          nxt_state = state_inc ? BIT_5 : BIT_6;
      BIT_5:          nxt_state = state_inc ? BIT_4 : BIT_5;
      BIT_4:          nxt_state = state_inc ? BIT_3 : BIT_4;
      BIT_3:          nxt_state = state_inc ? BIT_2 : BIT_3;
      BIT_2:          nxt_state = state_inc ? BIT_1 : BIT_2;
      BIT_1:          nxt_state = state_inc ? BIT_0 : BIT_1;
      BIT_0:          nxt_state = state_inc ? ACK   : BIT_0;
      ACK:            nxt_state = state_inc ? STOP  : ACK;
      STOP: begin
        nxt_state = (state_inc) ? ((tx_buf_full | hold_line_rx_mode) ? START:IDLE) : STOP;
        end
      default:
        nxt_state = IDLE;
    endcase
  end

  assign state_update = state_inc |
    ((reg_state==IDLE) & tx_buf_full & tx_enable) | ((~rx_shift_in) & rx_enable);

  // Registering outputs
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_state        <= IDLE;
    else if (state_update)
      reg_state        <= nxt_state[3:0];
    else if (~tx_enable & ~rx_enable)
      reg_state       <= IDLE;
  end

  // Load/shift TX register
  assign tx_buf_ctrl_load  = (((reg_state==IDLE) & tx_buf_full) |
                              ((reg_state==STOP) & tx_buf_full & state_inc));
  assign tx_buf_ctrl_shift =  ((reg_state>START) & state_inc);

  // reverse data
  // pragma coverage off
  integer i;
  // pragma coverage on
  always @(*) begin
    for(i = 0; i < 8; i = i + 1)
      tx_reversed_data[i] = tx_data[7-i];
  end

  assign nxt_tx_shift_buf = tx_buf_ctrl_load ? tx_reversed_data : {1'b1,tx_shift_buf[7:1]};

  // Registering TX shift register
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      tx_shift_buf    <= {8{1'b0}};
    else if (tx_buf_ctrl_shift | tx_buf_ctrl_load)
      tx_shift_buf    <= nxt_tx_shift_buf;
  end

  // Data output
  assign nxt_sdaout = rx_enable ? ~rx_ack_state : ((reg_state==START) ? 1'b0 :
                   (reg_state>START) ? tx_shift_buf[0] : 1'b1);

  //  sdaout generate
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_sdaout      <= 1'b1;
    else if (last_tx_state)
      reg_sdaout      <= hold_line_release_n ? 1'b1 : tx_buf_full;
    else
      reg_sdaout      <= nxt_sdaout;
  end

// ----------------------- Receive -----------------------
  assign rx_vote_enable = (tx_enable | rx_enable) &
    (reg_state >= BIT_7) & (reg_state <= ACK);
  assign nxt_rx_one_samples = rx_one_samples + {9'd0, sda_in};
  assign nxt_rx_zero_samples = rx_zero_samples + {9'd0, ~sda_in};
  assign rx_majority = nxt_rx_one_samples > nxt_rx_zero_samples;
  assign rx_sampled_bit = (rx_vote_enable & scl_in) ? rx_majority : rx_shift_in;

  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n) begin
      rx_one_samples  <= 10'd0;
      rx_zero_samples <= 10'd0;
    end else if (~scl_in | ~rx_vote_enable) begin
      rx_one_samples  <= 10'd0;
      rx_zero_samples <= 10'd0;
    end else begin
      rx_one_samples  <= nxt_rx_one_samples;
      rx_zero_samples <= nxt_rx_zero_samples;
    end
  end

  // Sync Reg for start condition
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n) begin
      rx_sync_in      <= 1'b1;
      rx_shift_in     <= 1'b1;
    end else if (scl_in) begin
      rx_sync_in      <= sda_in;
      rx_shift_in     <= rx_vote_enable ? rx_majority : rx_sync_in;
    end
  end

  assign rx_state_inc = state_inc & rx_enable;

  // Sample shift register when D7 is sampled
  assign rxbuf_sample  = ((reg_state==BIT_0) & rx_state_inc);
  assign rx_data       = rxbuf_sample ? nxt_rx_buf : {8{1'b0}};

  // Buffer full status
  assign nxt_rx_buf_full = rxbuf_sample | (rx_buf_full & (~rx_data_read));
  // Registering buffer full status
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      rx_buf_full     <= 1'b0;
    else if (rxbuf_sample | rx_data_read)
      rx_buf_full     <= nxt_rx_buf_full;
  end

  // Sample receive buffer
  assign nxt_rx_buf       = {rx_shift_buf, rx_sampled_bit};

  // Shift register
  assign nxt_rx_shift_buf = {rx_shift_buf[5:0], rx_sampled_bit};
  // Registering shift buffer
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      rx_shift_buf    <= {7{1'b0}};
    else if (rx_state_inc & (reg_state != IDLE))
      rx_shift_buf    <= nxt_rx_shift_buf;
  end

  assign nxt_rx_ack_state = receive_mode_ack ? 1'b0 : ((rxbuf_sample & rx_enable) ? nxt_rx_buf_full : 1'b0);

  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      rx_ack_state    <= 1'b0;
    else if (rxbuf_sample | reg_baud_tick)
      rx_ack_state    <= nxt_rx_ack_state;
  end

// ----------------------- SCL generator -----------------------

  assign scl_period = {1'b0, baud_div} + 11'd1;
  assign scl_high_cycles = ((scl_period + 11'd1) >> 1) | 10'd1;
  assign scl_low_cycles = scl_period - {1'b0, scl_high_cycles};
  assign timer_full = baud_div_en & (scl_cntr == ((reg_scl_state == SCL_IDLE) ?
    ((baud_div - 10'd1) >> 1) : (scl_high_cycles - 10'd1)));
  assign timer_half = baud_div_en & (scl_cntr == (scl_low_cycles >> 1));

  assign clear_scl_cntr = ((reg_state == IDLE) & (|scl_cntr)) |
    ((reg_scl_state == 2'd1) & timer_half);
  assign scl_cntr_window = (reg_state <= STOP) & (reg_state >= START);

  assign nxt_scl_cntr = clear_scl_cntr ? 10'd0 : ((timer_full) ? 10'd0 : (scl_cntr + 10'd1));
  assign load_scl_cntr = scl_cntr_window &
    (((reg_scl_state != 2'd3) | last_tx_state) | reg_baud_tick);

  // SCL counter
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      scl_cntr <= {10{1'd0}};
    else if(load_scl_cntr | clear_scl_cntr)
      scl_cntr <= nxt_scl_cntr;
  end


  // SCL state
  // 0 = Idle, 1 = low, 2 = high, 3 = low
  always @(*) begin
    case(reg_scl_state)
      SCL_IDLE: begin
        if(last_tx_state)
          nxt_scl_state = SCL_IDLE;
        else
          nxt_scl_state = (scl_cntr_window & timer_full) ? SCL_LOW_1 : SCL_IDLE;
      end
      SCL_LOW_1: begin
        if(timer_half)
          nxt_scl_state = ((reg_state == START) | last_tx_state) ? SCL_LOW_2 : SCL_HIGH;
        else
          nxt_scl_state = SCL_LOW_1;
      end
      SCL_HIGH: nxt_scl_state = timer_full ? SCL_LOW_2 : SCL_HIGH;
      SCL_LOW_2: begin
        if(last_tx_state & ((~tx_buf_full & tx_enable) | (~hold_line_rx_mode & rx_enable)))
          nxt_scl_state = timer_half ? SCL_IDLE : SCL_LOW_2;
        else
          nxt_scl_state = reg_baud_tick ? SCL_LOW_1 : SCL_LOW_2;
      end
      default: nxt_scl_state = SCL_IDLE;
    endcase
  end

  assign update_scl_state = reg_scl_state != nxt_scl_state;

  // Registering SCL state
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_scl_state      <= SCL_IDLE;
    else if (update_scl_state)
      reg_scl_state      <= nxt_scl_state;
    else if (~rx_enable & ~tx_enable)
      reg_scl_state      <= SCL_IDLE;
  end

  // SCL out state machine
  always @(*) begin
    case (reg_scl_state)
    0:  nxt_sclout = reg_line_holded ? 1'b0 : 1'b1;
    1:  nxt_sclout = 1'b0;
    2:  nxt_sclout = 1'b1;
    3:  nxt_sclout = 1'b0;
    default:
      nxt_sclout = 1'b0;
    endcase
  end

  // sclout generate
  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_sclout      <= 1'b1;
    else
      reg_sclout      <= nxt_sclout;
  end

  assign scl_out_n = (tx_enable | rx_enable) ? ~reg_sclout : 1'd0;

  wire drive_enable_tx = tx_enable;
  wire drive_enable_rx = (rx_enable & ~hold_line_release_n & ~hold_line_rx_mode & (reg_state == STOP));
  wire drive_enable = drive_enable_tx | drive_enable_rx | rx_ack_state;
  assign sda_out_n = drive_enable ? ~reg_sdaout : 1'd0;

// Start bit detector

  wire update_line_holded;
  assign update_line_holded = ((~reg_line_holded) & (reg_scl_state == SCL_LOW_1))
    | ((~hold_line_release_n) & (reg_state != WAIT_FOR_TICK) & (reg_state != START));

  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n)
      reg_line_holded     <= 1'b0;
    else if(update_line_holded)
      reg_line_holded   <= hold_line_release_n;
  end

// Stop bit detector

  reg reg_start_condition;
  reg reg_stop_condition;
  reg one_clk_delay;

  assign stop_condition = scl_in & (previous_sda == 1'b0) &
    (sda_in == 1'b1);

  assign start_condition = scl_in & (previous_sda == 1'b1) &
    (sda_in == 1'b0);

  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n) begin
      one_clk_delay       <= 1'b0;
      previous_sda        <= 1'b1;
      reg_start_condition <= 1'b0;
      reg_stop_bit_error  <= 1'b0;
    end else begin
      one_clk_delay <= 1'b0;
      if (start_condition) begin
        if (~reg_stop_condition)
          reg_stop_bit_error <= 1'b1;
        else
          reg_stop_bit_error <= 1'b0;
        reg_start_condition  <= 1'b1;
      end else if (nxt_state == IDLE) begin
        if (one_clk_delay)
          reg_start_condition <= 1'b0;
        one_clk_delay <= 1'b1;
      end
      previous_sda          <= sda_in;
    end
  end

  always @(posedge clk or negedge reset_n)
  begin
    if (~reset_n) begin
      reg_stop_condition <= 1'b1;
    end else begin
      if(stop_condition) begin
        reg_stop_condition <= 1'b1;
      end else if(start_condition) begin
          reg_stop_condition <= 1'b0;
      end
    end
  end

  assign stop_bit_error = reg_stop_bit_error;

endmodule
