`timescale 1ns/1fs

module tbench();

localparam TIMEOUT = 50_000_000;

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

wire SCL;

wire SDA_master;
wire SDA_slave;

pullup(SDA_master);
pullup(SDA_slave);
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
wire clk_i2c_select;

wire pull_up_control = 1'b0;

mixed_top #(
    .QUAD_COUNT(QUAD_COUNT)
) mixed_top_inst (
    .SCL(SCL),
    .SDA(SDA_master),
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

int TI;

wire slave_en = ((tbench.M24AA04_inst.SDA_OE == 1'b1) && (tbench.mixed_top_inst.mixed_pad_ring_inst.sda_oen != 1'b0));
reg slave_en_dlyd=0;
always @(slave_en)begin
  slave_en_dlyd <= #(900ns) slave_en;
end

assign clk_i2c_select = 1'b1; //NOTE change MAX_N_NOISE if you changed this signal
localparam P_IRRITATE = 00;
localparam MAX_N_NOISE = 0; //(clk_i2c_select==1'b1)? 1 : 5;
irritator #(
  .P_IRRITATE(P_IRRITATE),
  .MAX_N_NOISE(MAX_N_NOISE)
  ) irritator_inst (
  .clk_noise(clk_2M),
  .SCL(SCL),
  .SDA_master(SDA_master),
  .slave_en(slave_en | slave_en_dlyd),
  .SDA_slave(SDA_slave)
);

M24AA04 #() M24AA04_inst (
    .SDA(SDA_slave),
    .SCL(SCL),
    .WP(1'b1),
    .RESET(1'b0)
);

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
    if(!$value$plusargs("TI=%d", TI))     TI = -1;

    if(FSDB == 1'b1) begin
        $fsdbDumpfile("dump.fsdb");
        $fsdbDumpvars();
    end else if(VCD == 1'b1) begin
        $dumpfile("dump.vcd");
        $dumpvars();
    end
end

// dpi interface
import "DPI-C" context function void checker_interface(input int array[], int);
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

        checker_interface(signals, 1);
      end
    end
end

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
        signals_i2c[0] = {29'h0, mixed_top_inst.controller_inst.reset_n, {(SDA_master === 1'b0)? 1'b0 : 1'b1, (SCL === 1'b0)? 1'b0 : 1'b1}};
        i2c_shadow_interface(signals_i2c);
    end
end

export "DPI-C" function sim_exit;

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

module irritator #(
    parameter P_IRRITATE = 20,
    parameter MAX_N_NOISE = 1
) (
    input wire clk_noise,
    input wire SCL,
    inout wire SDA_master,
    input wire slave_en,
    inout wire SDA_slave
);

    wire master_in;
    wire slave_in;

    reg noisy_sda;
    integer rand_value;
    integer noise_count;

    assign master_in = SDA_master;
    assign slave_in  = SDA_slave;

    always @(negedge clk_noise) begin
        rand_value = $urandom_range(1, 100);

        if (rand_value <= P_IRRITATE) begin
            if(SCL == 1'b1) begin
                if(noise_count < MAX_N_NOISE) begin
                  noisy_sda = ~slave_in;
                  noise_count++;
                end
                else begin
                  noisy_sda = slave_in;
                end
            end
            else begin
                noisy_sda = ~slave_in;
            end
        end
        else begin
            noisy_sda = slave_in;
        end
    end

    always @(negedge SCL) begin
      noise_count = 0;
    end


    // Master -> Slave: unchanged
    assign SDA_slave = slave_en ? 1'bz : master_in;

    // Slave -> Master: possibly corrupted
    assign SDA_master = slave_en ? noisy_sda : 1'bz;

endmodule
