`timescale 1ns/1fs

module tbench();

localparam TIMEOUT = 30_000_000;

parameter real clk10x_FREQ = 500_000_000;
parameter real clk10x_PERIOD = 1000000000.0 / clk10x_FREQ;
parameter real BANG_PERIOD = clk10x_PERIOD / 4.0;

integer exit_code = 0;
reg dv_terminate = 1'b0;
reg timeout_terminate = 1'b0;

localparam CLK_2M_PERIOD = 500ns;
localparam CLK_400M_PERIOD = 2.5ns;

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

always @(bang_clk) begin
    #(BANG_PERIOD/2) bang_clk <= ~bang_clk;
end

initial begin
  #(200) pll_lock = 1;
end

reg rx;
wire tx;

wire des_cdr_clk;

cdr #(
  .FREQ_MHZ(clk10x_FREQ)
) cdr_inst_0 (
  .stream_lane(rx),
  .clock(des_cdr_clk),
  .data()
);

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

wire reset_n = mixed_top_inst.controller_inst.reset_n;

wire lock;
wire clk_i2c_select = 1'b1;

wire pull_up_control = 1'b1;

mixed_top #(
    .QUAD_COUNT(QUAD_COUNT)
) mixed_top_inst (
    .SCL(SCL),
    .SDA(SDA),
    .clk_2M(clk_2M),
    .clk_2M_en_BAR(clk_2M_en_BAR),
    .clk_i2c_select(clk_i2c_select),
    .quads(),
    .rx_clk_out(),
    .lock(lock),
    .pull_up_control(pull_up_control),
    .por_n(por_n),
    .cdr_enable(),
    .cdr_rstn(),
    .cdr_init(),
    .cdr_lock(1'b1),
    .cdr_fstclk(des_cdr_clk),
    .quads_pll_rstn(),
    .quads_pll_clk(),
    .quads_clk(clk_400M),
    .quads_pll_lock(),
    .rx_stream_lane(rx),
    .en_lane(),
    .vsel(),
    .vsel_lane(),
    .pre_emp_lane(),
    .tx_stream_lane(tx)
);

// No EEPROM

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
        $fsdbDumpvars();
    end else if(VCD == 1'b1) begin
        $dumpfile("dump.vcd");
        $dumpvars();
    end
end

// dpi interface
import "DPI-C" context function void none_checker_interface();
import "DPI-C" context function void i2c_shadow_interface(input int array[]);
import "DPI-C" function void i2c_shadow_eos();
import "DPI-C" function void i2c_shadow_init();

initial begin
    i2c_shadow_init();
end

int signals_i2c[2];

always @(posedge clk_2M) begin
    if (reset_n) begin
        none_checker_interface();
    end
end

`define SM_EN
`undef SM_EN

`ifdef SM_EN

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
`endif

import "DPI-C" context function void trick_box_interface(input int array[]);
import "DPI-C" function void trick_box_eos();
import "DPI-C" function void trick_box_init();

initial begin
  trick_box_init();
end

int dummy[1];

always @(posedge bang_clk) begin
  trick_box_interface(dummy);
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
  rx        <= ((array[0] >> 2) & 32'h1);
endfunction

function void check_tx(int signal);
endfunction

function void drive_quads_debug(int signal1, int signal2);
endfunction

function void drive_debug1(int signal);
endfunction

function void drive_debug2(int signal);
endfunction

function void drive_debug3(int signal);
endfunction

function void sim_exit(int code);
    $error("%t Test Ended due to DV Error with code:%d!\n",$time, code);
    exit_code = code;
    dv_terminate = 1'b1;
endfunction

always @(posedge dv_terminate or posedge timeout_terminate) begin
    i2c_shadow_eos();
    $finish(exit_code);
end

endmodule
