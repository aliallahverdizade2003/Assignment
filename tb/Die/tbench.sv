`timescale 1ns/1fs

module tbench();

`ifdef USE_CPP_RANDOM_CLOCK
localparam TIMEOUT = 3_000_000;
`else
// The stimulus runs for 10 ms after the EEPROM startup and reset.
localparam TIMEOUT = 15_000_000;
`endif

parameter real clk10x_FREQ = 500_000_000;
parameter real clk10x_PERIOD = 1000000000.0 / clk10x_FREQ;

`ifdef USE_CPP_RANDOM_CLOCK
  parameter real BANG_PERIOD = clk10x_PERIOD / 16.0;
`else
  parameter real BANG_PERIOD = clk10x_PERIOD / 4.0;
`endif

integer exit_code = 0;
reg dv_terminate = 1'b0;
reg timeout_terminate = 1'b0;

localparam CLK_2M_PERIOD = 500ns;
localparam CLK_400M_PERIOD = 2.5ns;

parameter int CDR_CLK_JITTER = 2; // 125 ps steps in USE_CPP_RANDOM_CLOCK
parameter int QUADS_CLK_JITTER = 2; // 125 ps steps in USE_CPP_RANDOM_CLOCK
parameter int RX_INPUT_DELAY_PS = 50; // Maximum advance or delay of each RX bit in ps
`ifdef USE_CPP_RANDOM_CLOCK
localparam bit CPP_CDR_ACTIVE = (CDR_CLK_JITTER > 0);
localparam bit CPP_QUADS_ACTIVE = (QUADS_CLK_JITTER > 0);
localparam bit CPP_RX_DELAY_ACTIVE = (RX_INPUT_DELAY_PS > 0);
localparam int CDR_JITTER_TICKS = !CPP_CDR_ACTIVE ? 0 : (CDR_CLK_JITTER > 3 ? 3 : CDR_CLK_JITTER);
localparam int QUADS_JITTER_TICKS = !CPP_QUADS_ACTIVE ? 0 : (QUADS_CLK_JITTER > 4 ? 4 : QUADS_CLK_JITTER);
localparam real RX_LOOKAHEAD = 4.0 * BANG_PERIOD;
`endif

reg bang_clk;

reg clk;
reg clk10x;

reg pll_lock;

initial begin
  $display("Fast Clock Freq = %d", clk10x_FREQ);
  bang_clk = 0;
  clk = 0;
  clk10x = 0;
  pll_lock = 0;
end

initial begin
`ifdef USE_CPP_RANDOM_CLOCK
    // Keep the first DPI tick, and therefore RX launch times, on the legacy grid.
    if (!CPP_CDR_ACTIVE) #(clk10x_PERIOD / 8.0 - BANG_PERIOD / 2.0);
`endif
    forever #(BANG_PERIOD/2) bang_clk <= ~bang_clk;
end

initial begin
  #(200) pll_lock = 1;
end

reg rx;
reg rx_p1;
reg rx_p1_n;
wire tx;


always @(rx) begin
  #(clk10x_PERIOD/4 + 1.5ns/4) rx_p1 = rx;
  rx_p1_n = !rx;
end
`ifdef USE_CPP_RANDOM_CLOCK
reg rx_nominal;
int rx_launch = 0;

initial if (CPP_RX_DELAY_ACTIVE) rx = 1'b0;

// Each request arrives half a bit before the nominal launch time.
always @(posedge rx_launch[0]) begin
    automatic int offset_ps = (rx_launch >> 2) - RX_INPUT_DELAY_PS;
    automatic logic next_bit = rx_launch[1];
    #(RX_LOOKAHEAD + offset_ps * 1ps) rx <= reset_n ? next_bit : 1'b0;
end
`endif

wire cdr_fstclk_source;

wire des_cdr_clk;

cdr #(
  .FREQ_MHZ(clk10x_FREQ)
) cdr_inst_0 (
`ifdef USE_CPP_RANDOM_CLOCK
  // Keep the recovered clock independent of the RX input delay under test.
  .stream_lane(CPP_RX_DELAY_ACTIVE ? rx_nominal : rx),
`else
  .stream_lane(rx),
`endif
  .clock(des_cdr_clk),
  .data()
);

`ifdef USE_CPP_RANDOM_CLOCK
assign cdr_fstclk_source = CPP_CDR_ACTIVE ? clk10x : des_cdr_clk;
`else
assign cdr_fstclk_source = des_cdr_clk;
`endif

wire ser_cdr_clk;

cdr #(
  .FREQ_MHZ(clk10x_FREQ)
) cdr_inst_1 (
  .stream_lane(tx),
  .clock(ser_cdr_clk),
  .data()
);

wire SDA;
wire SCL;

pullup(SDA);
pullup(SCL);

reg por_n = 0;
reg clk_2M;
wire clk_2M_en_BAR;
reg clk_400M;
wire clk_400M_locked;
reg quads_pll_lock = 0;

`ifdef USE_CPP_RANDOM_CLOCK
reg cpp_quads_clk = 1'b0;
reg cpp_quads_clk_negedge = 1'b0;
// With CDR jitter the nominal QUAD edge falls on the falling bang edge.
always @(negedge bang_clk) begin
    if (CPP_CDR_ACTIVE && CPP_QUADS_ACTIVE) cpp_quads_clk_negedge <= cpp_quads_clk;
end
wire quads_clk_source = CPP_QUADS_ACTIVE
                        ? (CPP_CDR_ACTIVE ? cpp_quads_clk_negedge : cpp_quads_clk)
                        : clk_400M;
`else
wire quads_clk_source = clk_400M;
`endif

initial begin
    #(10000) por_n <= 1'b1;
end

initial begin
    clk_2M <= 1'b0;
end

always @(*) begin
    if (clk_2M_en_BAR == 1'b0) begin
        #(CLK_2M_PERIOD/2) clk_2M <= ~clk_2M;
    end
end

initial begin
    clk_400M <= 1'b0;
end

always @(*) begin
    #(CLK_400M_PERIOD/2) clk_400M <= ~clk_400M;
end

localparam QUAD_COUNT = 8;

wire param_okay;
wire reset_n = mixed_top_inst.controller_inst.reset_n;
reg reset_n_p1 = 0;
reg reset_n_p2 = 0;

always @(posedge clk_400M) begin
  reset_n_p2 <= reset_n_p1;
  reset_n_p1 <= reset_n;
end

wire lock;
wire clk_i2c_select = 1'b1;
wire [31:0] quads;
wire rx_clk_out;

wire quads_pll_rstn;
wire quads_pll_clk;

// FIXME: Model PLL
initial begin
    @(posedge quads_pll_rstn);
    repeat(100) begin
      @(negedge quads_clk_source);
    end
    quads_pll_lock = 1'b1;
end

CKMUX2D0BWP7T CKMUX2D0BWP7T_inst (.S(quads_pll_lock),.I0(1'b0),.I1(quads_clk_source),.Z(clk_400M_locked));
///////////////////

wire pull_up_control = 1'b0;

mixed_top #(
    .QUAD_COUNT(QUAD_COUNT)
) mixed_top_inst (
    .SCL(SCL),
    .SDA(SDA),
    .clk_2M(clk_2M),
    .clk_2M_en_BAR(clk_2M_en_BAR),
    .clk_i2c_select(clk_i2c_select),
    .quads(quads),
    .rx_clk_out(rx_clk_out),
    .lock(lock),
    .pull_up_control(pull_up_control),
    .por_n(por_n),
    .cdr_enable(),
    .param_okay(param_okay),
    .cdr_rstn(),
    .cdr_init(),
    .cdr_lock(1'b1),
    .cdr_fstclk(cdr_fstclk_source),
    .quads_pll_rstn(quads_pll_rstn),
    .quads_pll_clk(quads_pll_clk),
    .quads_clk(clk_400M_locked),
    .quads_pll_lock(quads_pll_lock),
`ifdef USE_CPP_RANDOM_CLOCK
    .rx_stream_lane((CPP_CDR_ACTIVE || CPP_RX_DELAY_ACTIVE) ? rx : rx_p1),
`else
    .rx_stream_lane(rx_p1),
`endif
    .en_lane(),
    .vsel(),
    .vsel_lane(),
    .pre_emp_lane(),
    .tx_stream_lane(tx)
);

M24AA04 #() M24AA04_inst (
    .SDA(SDA),
    .SCL(SCL),
    .WP(1'b1),
    .RESET(1'b0)
);

`include "params.vh"

genvar k;
generate
  for (k = 0; k < QUAD_COUNT; k = k + 1) begin : seed_receiver_inst
    if (Mode[(2*k+1):(2*k)] == 2'b00) begin
      if (OE[k] == 1'b1) begin
        seed_receiver #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Output_phase[(10*k+9):(10*k)])
        ) seed_receiver_inst_0 (
          .reset_n(quads_pll_lock),
          .clock_400M(clk_400M_locked),
          .data(quads[4*k+0]),
          .error()
        );

        seed_receiver #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Output_phase[(10*k+9):(10*k)])
        ) seed_receiver_inst_1 (
          .reset_n(quads_pll_lock),
          .clock_400M(clk_400M_locked),
          .data(quads[4*k+1]),
          .error()
        );

        seed_receiver #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Output_phase[(10*k+9):(10*k)])
        ) seed_receiver_inst_2 (
          .reset_n(quads_pll_lock),
          .clock_400M(clk_400M_locked),
          .data(quads[4*k+2]),
          .error()
        );

        seed_receiver #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Output_phase[(10*k+9):(10*k)])
        ) seed_receiver_inst_3 (
          .reset_n(quads_pll_lock),
          .clock_400M(clk_400M_locked),
          .data(quads[4*k+3]),
          .error()
        );
      end
    end else if (Mode[(2*k+1):(2*k)] == 2'b01) begin
      seed_receiver #(
        .SEED(32'hdeadbeef),
        .FREQ_MHZ(50),
        .PHASE_POS(Output_phase[(10*k+9):(10*k)])
      ) seed_receiver_inst_0 (
        .reset_n(quads_pll_lock),
        .clock_400M(clk_400M_locked),
        .data(quads[4*k+2]),
        .error()
      );

      seed_receiver #(
        .SEED(32'hdeadbeef),
        .FREQ_MHZ(50),
        .PHASE_POS(Output_phase[(10*k+9):(10*k)])
      ) seed_receiver_inst_1 (
        .reset_n(quads_pll_lock),
        .clock_400M(clk_400M_locked),
        .data(quads[4*k+3]),
        .error()
      );
    end else if (Mode[(2*k+1):(2*k)] == 2'b10) begin
      seed_receiver #(
        .SEED(32'hdeadbeef),
        .FREQ_MHZ(100),
        .PHASE_POS(Output_phase[(10*k+9):(10*k)])
      ) seed_receiver_inst_0 (
        .reset_n(quads_pll_lock),
        .clock_400M(clk_400M_locked),
        .data(quads[4*k+2]),
        .error()
      );
    end else begin // SPI
    end
  end
endgenerate

generate
  for (k = 0; k < QUAD_COUNT; k = k + 1) begin : seed_sender_inst
    if (Mode[(2*k+1):(2*k)] == 2'b00) begin
      if (OE[k] == 1'b0) begin
        seed_sender #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Input_phase[(10*k+9):(10*k)])
        ) seed_sender_inst_0 (
          .reset_n(quads_pll_lock),
          .clock_400M(quads_clk_source),
          .data(quads[4*k+0])
        );

        seed_sender #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Input_phase[(10*k+9):(10*k)])
        ) seed_sender_inst_1 (
          .reset_n(quads_pll_lock),
          .clock_400M(quads_clk_source),
          .data(quads[4*k+1])
        );

        seed_sender #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Input_phase[(10*k+9):(10*k)])
        ) seed_sender_inst_2 (
          .reset_n(quads_pll_lock),
          .clock_400M(quads_clk_source),
          .data(quads[4*k+2])
        );

        seed_sender #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Input_phase[(10*k+9):(10*k)])
        ) seed_sender_inst_3 (
          .reset_n(quads_pll_lock),
          .clock_400M(quads_clk_source),
          .data(quads[4*k+3])
        );
      end
    end else if (Mode[(2*k+1):(2*k)] == 2'b01) begin
      seed_sender #(
        .SEED(32'hdeadbeef),
        .FREQ_MHZ(50),
        .PHASE_POS(Input_phase[(10*k+9):(10*k)])
      ) seed_sender_inst_0 (
        .reset_n(quads_pll_lock),
        .clock_400M(quads_clk_source),
        .data(quads[4*k+0])
      );

      seed_sender #(
        .SEED(32'hdeadbeef),
        .FREQ_MHZ(50),
        .PHASE_POS(Input_phase[(10*k+9):(10*k)])
      ) seed_sender_inst_1 (
        .reset_n(quads_pll_lock),
        .clock_400M(quads_clk_source),
        .data(quads[4*k+1])
      );
    end else if (Mode[(2*k+1):(2*k)] == 2'b10) begin
      seed_sender #(
        .SEED(32'hdeadbeef),
        .FREQ_MHZ(100),
        .PHASE_POS(Input_phase[(10*k+9):(10*k)])
      ) seed_sender_inst_0 (
        .reset_n(quads_pll_lock),
        .clock_400M(quads_clk_source),
        .data(quads[4*k+0])
      );
    end else begin // SPI
    end
  end
endgenerate

generate
  for (k = 0; k < QUAD_COUNT; k = k + 1) begin : tr_model_inst
    if (Mode[(2*k+1):(2*k)] == 2'b00) begin
    end else if (Mode[(2*k+1):(2*k)] == 2'b01) begin
    end else if (Mode[(2*k+1):(2*k)] == 2'b10) begin
    end else begin // SPI
      tr_model #(
        .BYTE_NUM(Byte_num[(7*k+5):(7*k)]),
        .CS_ACTIVE(Cs_Active_Level[k])
      ) tr_model_inst_0 (
        .reset_n(quads_pll_lock),
        .sclk(quads[4*k+3]),
        .sdi(quads[4*k+2]),
        .cs(quads[4*k+1]),
        .sdo(quads[4*k+0])
      );
    end
  end
endgenerate

// --------------------------------------------------------------------------------
// Sim timeout
// --------------------------------------------------------------------------------

task automatic timer(real timeout_in_ns);
    fork : wait_or_timeout
        begin
            #(timeout_in_ns * 1ns);
            $error("%t Test Ended due to timeout\n",$time);
            timeout_terminate = 1'b1;
            disable wait_or_timeout;
        end
        begin
            @(posedge dv_terminate);
            disable wait_or_timeout;
        end
    join
endtask

initial begin
  timer((TIMEOUT) / 1ns);
end

// --------------------------------------------------------------------------------
// Misc
// --------------------------------------------------------------------------------

// Format for time reporting
initial    $timeformat(-9, 0, " ns", 0);

// Dumping signals on demand
reg FSDB, VCD;
initial begin
    // Read runtime argument
    if(!$value$plusargs("FSDB=%b", FSDB)) FSDB = 1'b0;
    if(!$value$plusargs("VCD=%b", VCD))   VCD = 1'b0;

    if(FSDB == 1'b1) begin
        $fsdbDumpfile("dump.fsdb");
        // $dumpfile("mixed_pad_ring.evcd");
        $fsdbDumpvars();

        $fsdbDumpfile("stimulus.fsdb");
        $fsdbDumpvars(1, tbench.rx_p1, "+fsdbfile+stimulus.fsdb");
        $fsdbDumpvars(1, tbench.rx_p1_n, "+fsdbfile+stimulus.fsdb");
        $fsdbDumpvars(1, tbench.des_cdr_clk, "+fsdbfile+stimulus.fsdb");
        $fsdbDumpvars(1, tbench.mixed_top_inst.cdr_lock, "+fsdbfile+stimulus.fsdb");
        $dumpports(tbench.mixed_top_inst.mixed_pad_ring_inst, "mixed_pad_ring.evcd");
    end else if(VCD == 1'b1) begin
        $dumpfile("dump.vcd");
        $dumpvars();
    end
end

genvar i;
generate
  for (i = 0; i < 32; i = i + 1) begin: gen_quads
    wire quads_bit = quads[i];
    initial begin
      $fsdbDumpvars(1, quads_bit,"+fsdbfile+stimulus.fsdb");
    end
  end
endgenerate

// dpi interface
import "DPI-C" context function void checker_interface(input int array[], input int finish_on_passed);
import "DPI-C" context function void i2c_shadow_interface(input int array[]);
import "DPI-C" function void i2c_shadow_eos();
import "DPI-C" function void i2c_shadow_init();

initial begin
    i2c_shadow_init();
end

int signals[13];
int signals_i2c[2];

reg first_time = 1'b1;

always @(posedge clk_2M) begin
    if (reset_n) begin
      if (first_time) begin
        first_time <= 1'b0;
// PERL-X
// for my $i (0..7) { #QUAD_COUNT
//     print "        signals[$i] = {mixed_top_inst.Output_phase[10*$i+1:10*$i], mixed_top_inst.Input_phase[10*($i+1)-1:10*$i], mixed_top_inst.SPI_clkDiv[8*($i+1)-1:8*$i], mixed_top_inst.Cs_Active_Level[$i], mixed_top_inst.Byte_num[7*($i+1)-1:7*$i], mixed_top_inst.SPI_clkInv[1*($i+1)-1:1*$i], mixed_top_inst.Mode[2*($i+1)-1:2*$i], mixed_top_inst.OE[$i]};\n";
// }
// PERL-X

// PERL EXPANDED Start!
        signals[0] = {mixed_top_inst.Output_phase[10*0+1:10*0], mixed_top_inst.Input_phase[10*(0+1)-1:10*0], mixed_top_inst.SPI_clkDiv[8*(0+1)-1:8*0], mixed_top_inst.Cs_Active_Level[0], mixed_top_inst.Byte_num[7*(0+1)-1:7*0], mixed_top_inst.SPI_clkInv[1*(0+1)-1:1*0], mixed_top_inst.Mode[2*(0+1)-1:2*0], mixed_top_inst.OE[0]};
        signals[1] = {mixed_top_inst.Output_phase[10*1+1:10*1], mixed_top_inst.Input_phase[10*(1+1)-1:10*1], mixed_top_inst.SPI_clkDiv[8*(1+1)-1:8*1], mixed_top_inst.Cs_Active_Level[1], mixed_top_inst.Byte_num[7*(1+1)-1:7*1], mixed_top_inst.SPI_clkInv[1*(1+1)-1:1*1], mixed_top_inst.Mode[2*(1+1)-1:2*1], mixed_top_inst.OE[1]};
        signals[2] = {mixed_top_inst.Output_phase[10*2+1:10*2], mixed_top_inst.Input_phase[10*(2+1)-1:10*2], mixed_top_inst.SPI_clkDiv[8*(2+1)-1:8*2], mixed_top_inst.Cs_Active_Level[2], mixed_top_inst.Byte_num[7*(2+1)-1:7*2], mixed_top_inst.SPI_clkInv[1*(2+1)-1:1*2], mixed_top_inst.Mode[2*(2+1)-1:2*2], mixed_top_inst.OE[2]};
        signals[3] = {mixed_top_inst.Output_phase[10*3+1:10*3], mixed_top_inst.Input_phase[10*(3+1)-1:10*3], mixed_top_inst.SPI_clkDiv[8*(3+1)-1:8*3], mixed_top_inst.Cs_Active_Level[3], mixed_top_inst.Byte_num[7*(3+1)-1:7*3], mixed_top_inst.SPI_clkInv[1*(3+1)-1:1*3], mixed_top_inst.Mode[2*(3+1)-1:2*3], mixed_top_inst.OE[3]};
        signals[4] = {mixed_top_inst.Output_phase[10*4+1:10*4], mixed_top_inst.Input_phase[10*(4+1)-1:10*4], mixed_top_inst.SPI_clkDiv[8*(4+1)-1:8*4], mixed_top_inst.Cs_Active_Level[4], mixed_top_inst.Byte_num[7*(4+1)-1:7*4], mixed_top_inst.SPI_clkInv[1*(4+1)-1:1*4], mixed_top_inst.Mode[2*(4+1)-1:2*4], mixed_top_inst.OE[4]};
        signals[5] = {mixed_top_inst.Output_phase[10*5+1:10*5], mixed_top_inst.Input_phase[10*(5+1)-1:10*5], mixed_top_inst.SPI_clkDiv[8*(5+1)-1:8*5], mixed_top_inst.Cs_Active_Level[5], mixed_top_inst.Byte_num[7*(5+1)-1:7*5], mixed_top_inst.SPI_clkInv[1*(5+1)-1:1*5], mixed_top_inst.Mode[2*(5+1)-1:2*5], mixed_top_inst.OE[5]};
        signals[6] = {mixed_top_inst.Output_phase[10*6+1:10*6], mixed_top_inst.Input_phase[10*(6+1)-1:10*6], mixed_top_inst.SPI_clkDiv[8*(6+1)-1:8*6], mixed_top_inst.Cs_Active_Level[6], mixed_top_inst.Byte_num[7*(6+1)-1:7*6], mixed_top_inst.SPI_clkInv[1*(6+1)-1:1*6], mixed_top_inst.Mode[2*(6+1)-1:2*6], mixed_top_inst.OE[6]};
        signals[7] = {mixed_top_inst.Output_phase[10*7+1:10*7], mixed_top_inst.Input_phase[10*(7+1)-1:10*7], mixed_top_inst.SPI_clkDiv[8*(7+1)-1:8*7], mixed_top_inst.Cs_Active_Level[7], mixed_top_inst.Byte_num[7*(7+1)-1:7*7], mixed_top_inst.SPI_clkInv[1*(7+1)-1:1*7], mixed_top_inst.Mode[2*(7+1)-1:2*7], mixed_top_inst.OE[7]};
// PERL EXPANDED Ended!

        signals[8] = {mixed_top_inst.Output_phase[39:32], mixed_top_inst.Output_phase[29:22], mixed_top_inst.Output_phase[19:12], mixed_top_inst.Output_phase[9:2]};
        signals[9] = {mixed_top_inst.Output_phase[79:72], mixed_top_inst.Output_phase[69:62], mixed_top_inst.Output_phase[59:52], mixed_top_inst.Output_phase[49:42]};

        signals[10] = mixed_top_inst.Pads_driving_strength;
        signals[11] = mixed_top_inst.Cs_Activated_Delay;
        signals[12] = {mixed_top_inst.Reserved, mixed_top_inst.Debug_select, mixed_top_inst.Clock_driving_strength};

        checker_interface(signals, 0);
`ifndef USE_CPP_RANDOM_CLOCK
        shadow_model_init(signals);
`endif
      end
    end
end

//`ifndef USE_CPP_RANDOM_CLOCK
`define DBG
`undef DBG

always @(posedge clk_2M) begin
    if (~por_n) begin
    end else begin
`ifdef DBG
	signals_i2c[1] = {24'h0, mixed_top_inst.controller_inst.state};
`else
        signals_i2c[1] = 32'h0;
`endif
        signals_i2c[0] = {29'h0, mixed_top_inst.controller_inst.reset_n, {(SDA === 1'b0)? 1'b0 : 1'b1, (SCL === 1'b0)? 1'b0 : 1'b1}};
        i2c_shadow_interface(signals_i2c);
    end
end

import "DPI-C" context function void trick_box_interface(input int array[]);
import "DPI-C" function void trick_box_eos();
import "DPI-C" function void trick_box_init();
import "DPI-C" function void trick_box_400M_interface();
import "DPI-C" function void params_init(input int array[]);
import "DPI-C" context function void shadow_model_eos();
import "DPI-C" function void shadow_model_init(input int array[]);
import "DPI-C" context function void shadow_model_fast_pos_rx_interface(input int signals);
import "DPI-C" context function void shadow_model_fast_neg_rx_interface(input int signals);
import "DPI-C" context function void shadow_model_fast_pos_tx_interface(input int signals);
import "DPI-C" context function void shadow_model_fast_neg_tx_interface(input int signals);
`ifndef USE_CPP_RANDOM_CLOCK
import "DPI-C" context function void shadow_model_400M_interface(input int signals_i);
import "DPI-C" function void shadow_model_400M_check_output(input int signals_o);
`endif
import "DPI-C" context function void checker_pos_interface(input int signals);
import "DPI-C" context function void checker_neg_interface(input int signals);
import "DPI-C" function void checker_400M_interface();
import "DPI-C" function void checker_eos();

initial begin
  trick_box_init();
end

int params[13];

initial begin
// PERL-X
// for my $i (0..7) { #QUAD_COUNT
//     print "    params[$i] = {Output_phase[10*$i+1:10*$i], Input_phase[10*($i+1)-1:10*$i], SPI_clkDiv[8*($i+1)-1:8*$i], Cs_Active_Level[$i], Byte_num[7*($i+1)-1:7*$i], SPI_clkInv[1*($i+1)-1:1*$i], Mode[2*($i+1)-1:2*$i], OE[$i]};\n";
// }
// PERL-X

// PERL EXPANDED Start!
    params[0] = {Output_phase[10*0+1:10*0], Input_phase[10*(0+1)-1:10*0], SPI_clkDiv[8*(0+1)-1:8*0], Cs_Active_Level[0], Byte_num[7*(0+1)-1:7*0], SPI_clkInv[1*(0+1)-1:1*0], Mode[2*(0+1)-1:2*0], OE[0]};
    params[1] = {Output_phase[10*1+1:10*1], Input_phase[10*(1+1)-1:10*1], SPI_clkDiv[8*(1+1)-1:8*1], Cs_Active_Level[1], Byte_num[7*(1+1)-1:7*1], SPI_clkInv[1*(1+1)-1:1*1], Mode[2*(1+1)-1:2*1], OE[1]};
    params[2] = {Output_phase[10*2+1:10*2], Input_phase[10*(2+1)-1:10*2], SPI_clkDiv[8*(2+1)-1:8*2], Cs_Active_Level[2], Byte_num[7*(2+1)-1:7*2], SPI_clkInv[1*(2+1)-1:1*2], Mode[2*(2+1)-1:2*2], OE[2]};
    params[3] = {Output_phase[10*3+1:10*3], Input_phase[10*(3+1)-1:10*3], SPI_clkDiv[8*(3+1)-1:8*3], Cs_Active_Level[3], Byte_num[7*(3+1)-1:7*3], SPI_clkInv[1*(3+1)-1:1*3], Mode[2*(3+1)-1:2*3], OE[3]};
    params[4] = {Output_phase[10*4+1:10*4], Input_phase[10*(4+1)-1:10*4], SPI_clkDiv[8*(4+1)-1:8*4], Cs_Active_Level[4], Byte_num[7*(4+1)-1:7*4], SPI_clkInv[1*(4+1)-1:1*4], Mode[2*(4+1)-1:2*4], OE[4]};
    params[5] = {Output_phase[10*5+1:10*5], Input_phase[10*(5+1)-1:10*5], SPI_clkDiv[8*(5+1)-1:8*5], Cs_Active_Level[5], Byte_num[7*(5+1)-1:7*5], SPI_clkInv[1*(5+1)-1:1*5], Mode[2*(5+1)-1:2*5], OE[5]};
    params[6] = {Output_phase[10*6+1:10*6], Input_phase[10*(6+1)-1:10*6], SPI_clkDiv[8*(6+1)-1:8*6], Cs_Active_Level[6], Byte_num[7*(6+1)-1:7*6], SPI_clkInv[1*(6+1)-1:1*6], Mode[2*(6+1)-1:2*6], OE[6]};
    params[7] = {Output_phase[10*7+1:10*7], Input_phase[10*(7+1)-1:10*7], SPI_clkDiv[8*(7+1)-1:8*7], Cs_Active_Level[7], Byte_num[7*(7+1)-1:7*7], SPI_clkInv[1*(7+1)-1:1*7], Mode[2*(7+1)-1:2*7], OE[7]};
// PERL EXPANDED Ended!

    params[8] = {Output_phase[39:32], Output_phase[29:22], Output_phase[19:12], Output_phase[9:2]};
    params[9] = {Output_phase[79:72], Output_phase[69:62], Output_phase[59:52], Output_phase[49:42]};
    params[10] = Pads_driving_strength;
    params[11] = Cs_Activated_Delay;
    params[12] = {Reserved, Debug_select, Clock_driving_strength};

    params_init(params);
end

int jitter_var[1];

initial begin
`ifdef USE_CPP_RANDOM_CLOCK
  if (RX_INPUT_DELAY_PS < 0 || RX_INPUT_DELAY_PS > 65535 || RX_INPUT_DELAY_PS * 1ps >= RX_LOOKAHEAD)
    $fatal(1, "RX_INPUT_DELAY_PS must fit in 16 bits and be less than half an RX bit");
  jitter_var[0] = (RX_INPUT_DELAY_PS << 16) | (QUADS_JITTER_TICKS << 8) | CDR_JITTER_TICKS;
`else
  jitter_var[0] = CDR_CLK_JITTER;
`endif
end

always @(posedge bang_clk) begin
  if (reset_n_p2) begin
    trick_box_interface(jitter_var);
  end
end

always @(posedge quads_clk_source) begin
  if (reset_n_p2) begin
    trick_box_400M_interface();
  end
end

always @(posedge clk_400M_locked) begin
`ifndef USE_CPP_RANDOM_CLOCK
  shadow_model_400M_interface(quads);
`endif
  checker_400M_interface();
end

`ifndef USE_CPP_RANDOM_CLOCK
// Sample the registered DUT outputs after the rising-edge updates have settled.
always @(negedge clk_400M_locked) begin
  shadow_model_400M_check_output(mixed_top_inst.quads_o_reged);
end

wire clkFastShadowRx = cdr_fstclk_source;

always @(posedge clkFastShadowRx) begin
  if (reset_n_p2) shadow_model_fast_pos_rx_interface({rx});
end

always @(negedge clkFastShadowRx) begin
  if (reset_n_p2) shadow_model_fast_neg_rx_interface({rx});
end
`endif

`ifdef USE_CPP_RANDOM_CLOCK
reg tx_midpoint_clk = 1'b0;
int tx_sample_plan = 0;

// Each request accompanies a DDR launch edge and carries the distance to the next.
always @(posedge tx_sample_plan[0]) begin
    automatic int edge_spacing = tx_sample_plan >> 2;
    automatic logic next_level = tx_sample_plan[1];
    #(edge_spacing * BANG_PERIOD / 2.0) tx_midpoint_clk <= next_level;
end

wire clkFastCheckerTx = CPP_CDR_ACTIVE ? tx_midpoint_clk : ser_cdr_clk;
`else
wire clkFastCheckerTx = ser_cdr_clk;

always @(posedge ser_cdr_clk) begin
  if (quads_pll_lock) shadow_model_fast_pos_tx_interface({tx});
end

always @(negedge ser_cdr_clk) begin
  if (quads_pll_lock) shadow_model_fast_neg_tx_interface({tx});
end
`endif

always @(posedge clkFastCheckerTx) begin
  checker_pos_interface({tx});
end

always @(negedge clkFastCheckerTx) begin
  checker_neg_interface({tx});
end

export "DPI-C" function drive;
export "DPI-C" function check_tx;
export "DPI-C" function drive_debug1;
export "DPI-C" function drive_debug2;
export "DPI-C" function drive_debug3;
export "DPI-C" function drive_quads_debug;
export "DPI-C" function sim_exit;

function void drive(int array [6]);
  clk       <= (array[0]        & 32'h1);
  clk10x    <= ((array[0] >> 1) & 32'h1);
`ifdef USE_CPP_RANDOM_CLOCK
  cpp_quads_clk <= ((array[0] >> 3) & 32'h1);
  if (CPP_CDR_ACTIVE) tx_sample_plan <= array[2];
  if (CPP_RX_DELAY_ACTIVE) begin
    rx_nominal <= reset_n_p2 ? ((array[0] >> 2) & 32'h1) : 1'b0;
    rx_launch <= array[1];
    if (!reset_n_p2) rx <= 0;
  end else
`endif
  if (reset_n_p2) begin
    rx <= ((array[0] >> 2) & 32'h1);
  end else begin
    rx <= 0;
  end
endfunction

reg shadow_tx;

function void check_tx(int signal);
    shadow_tx <= ((signal >> 0) & 32'h01);
endfunction

reg [31:0] shadow_quads_out;
reg [31:0] shadow_quads_out_en;

function void drive_quads_debug(int signal1, int signal2);
    shadow_quads_out <= signal1;
    shadow_quads_out_en <= signal2;
endfunction

integer debug1;
integer debug2;
integer debug3;
integer debug4;

function void drive_debug1(int signal1, int signal2, int signal3, int signal4);
    debug1 <= signal1;
    debug2 <= signal2;
    debug3 <= signal3;
    debug4 <= signal4;
endfunction

integer debug5;
integer debug6;
integer debug7;
integer debug8;
integer debug9;

function void drive_debug2(int signal1, int signal2, int signal3, int signal4);
    debug5 <= signal1;
    debug6 <= signal2;
    debug7 <= signal3;
    debug8 <= signal4;
endfunction

function void drive_debug3(int signal1);
    debug9 <= signal1;
endfunction

function void sim_exit(int code);
    if (code != 0) $error("%t Test Ended due to DV Error with code:%d!\n",$time, code);
    exit_code = code;
    dv_terminate = 1'b1;
endfunction

always @(posedge dv_terminate or posedge timeout_terminate) begin
`ifndef USE_CPP_RANDOM_CLOCK
    shadow_model_eos();
`endif
    trick_box_eos();
    i2c_shadow_eos();
    checker_eos();
    if (exit_code != 0 || timeout_terminate) begin
      $display("\n** TEST FAILED **\n");
    end else begin
      $display("\n** TEST PASSED **\n");
    end
    $finish(exit_code);
end

endmodule
