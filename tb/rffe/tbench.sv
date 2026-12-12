`timescale 1ns/1fs

module tbench();

localparam TIMEOUT = 2_512_000;

parameter real clk10x_FREQ = 500_000_000;
parameter real clk10x_PERIOD = 1000000000.0 / clk10x_FREQ;
parameter real BANG_PERIOD = clk10x_PERIOD / 4.0;

reg eos = 0;
integer exit_code = 0;
reg dv_terminate = 1'b0;
reg timeout_terminate = 1'b0;

localparam CLK_2M_PERIOD = 500ns;
localparam CLK_400M_PERIOD = 2.5ns;

reg bang_clk;

reg clk;

reg pll_lock;

initial begin
  $display("Fast Clock Freq = %d", clk10x_FREQ);
  bang_clk = 0;
  clk = 0;
  pll_lock = 0;
end

always @(bang_clk) begin
    #(BANG_PERIOD/2) bang_clk <= ~bang_clk;
end

initial begin
  #(200) pll_lock = 1;
end

reg rx;
reg rx_p1;
reg rx_n;
wire tx;

always @(rx) begin
  #(clk10x_PERIOD/4 + 1.5ns/4) rx_p1 = rx;
end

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
wire clk_400M_locked;
reg quads_pll_lock = 0;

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
//wire reset_n = param_okay;
wire reset_n = mixed_top_inst.controller_inst.reset_n;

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
      @(negedge clk_400M);
    end
    quads_pll_lock = 1'b1;
end

CKMUX2D0BWP7T CKMUX2D0BWP7T_inst (.S(quads_pll_lock),.I0(1'b0),.I1(clk_400M),.Z(clk_400M_locked));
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
    .cdr_fstclk(des_cdr_clk),
    .quads_pll_rstn(quads_pll_rstn),
    .quads_pll_clk(quads_pll_clk),
    .quads_clk(clk_400M_locked),
    .quads_pll_lock(quads_pll_lock),
    .rx_stream_lane(rx_p1),
    .en_lane(),
    .vsel(1'b1),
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
          .clock_400M(clk_400M),
          .data(quads[4*k+0])
        );

        seed_sender #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Input_phase[(10*k+9):(10*k)])
        ) seed_sender_inst_1 (
          .reset_n(quads_pll_lock),
          .clock_400M(clk_400M),
          .data(quads[4*k+1])
        );

        seed_sender #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Input_phase[(10*k+9):(10*k)])
        ) seed_sender_inst_2 (
          .reset_n(quads_pll_lock),
          .clock_400M(clk_400M),
          .data(quads[4*k+2])
        );

        seed_sender #(
          .SEED(32'hdeadbeef),
          .FREQ_MHZ(25),
          .PHASE_POS(Input_phase[(10*k+9):(10*k)])
        ) seed_sender_inst_3 (
          .reset_n(quads_pll_lock),
          .clock_400M(clk_400M),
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
        .clock_400M(clk_400M),
        .data(quads[4*k+0])
      );

      seed_sender #(
        .SEED(32'hdeadbeef),
        .FREQ_MHZ(50),
        .PHASE_POS(Input_phase[(10*k+9):(10*k)])
      ) seed_sender_inst_1 (
        .reset_n(quads_pll_lock),
        .clock_400M(clk_400M),
        .data(quads[4*k+1])
      );
    end else if (Mode[(2*k+1):(2*k)] == 2'b10) begin
      seed_sender #(
        .SEED(32'hdeadbeef),
        .FREQ_MHZ(100),
        .PHASE_POS(Input_phase[(10*k+9):(10*k)])
      ) seed_sender_inst_0 (
        .reset_n(quads_pll_lock),
        .clock_400M(clk_400M),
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
      // Byte_num should be 11
      // CS_ACTIVE should be 0
      wire protocol_select_i = 1'b0; // SPI
      wire [4:0] shared_pad_i;
      wire [3:2] shared_pad_o;
      wire [3:2] shared_pad_oen;
      wire [3:2] shared_pad_pe;
      wire [8:0] MUX_Reg01_B8_0;
      wire [8:0] MUX_Reg01_B17_9;
      wire [8:0] MUX_Reg01_B26_18;
      wire [8:0] MUX_Reg01_B35_27;
      wire [8:0] Reg2_B8_0;
      wire [8:0] Reg2_B17_9;
      wire [8:0] Reg2_B26_18;
      wire [8:0] Reg2_B35_27;
      wire [8:0] Reg3_B8_0;
      wire [8:0] Reg3_B17_9;
      wire [8:0] Reg3_B26_18;
      wire [8:0] Reg3_B35_27;
      wire [8:0] Reg4_B8_0;
      wire [8:0] Reg4_B17_9;
      wire [8:0] Reg4_B26_18;
      wire [8:0] Reg4_B35_27;
      wire [8:0] Reg5_B8_0;
      wire [8:0] Reg5_B17_9;
      wire [8:0] Reg5_B26_18;
      wire [8:0] Reg5_B35_27;
      wire [8:0] Reg6_B8_0;
      wire [8:0] Reg6_B17_9;
      wire [8:0] Reg6_B26_18;
      wire [8:0] Reg6_B35_27;
      wire [8:0] Reg7_B8_0;
      wire [8:0] Reg7_B17_9;
      wire [8:0] Reg7_B26_18;
      wire [8:0] Reg7_B35_27;
      wire [8:0] Reg8_B8_0;
      wire [8:0] Reg8_B17_9;
      wire [8:0] Reg8_B26_18;
      wire [8:0] Reg8_B35_27;
      wire [8:0] Reg9_B8_0;
      wire [8:0] Reg9_B17_9;
      wire [8:0] Reg9_B26_18;
      wire [8:0] Reg9_B35_27;
      wire [8:0] Reg10_B8_0;
      wire [8:0] Reg10_B17_9;
      wire [8:0] Reg10_B26_18;
      wire [8:0] Reg10_B35_27;
      wire [8:0] Reg11_B8_0;
      wire [8:0] Reg11_B17_9;
      wire [8:0] Reg11_B26_18;
      wire [8:0] Reg11_B35_27;
      wire RxEn = 1'b1; // MUX_Reg01 == Reg0
      wire [6:0] temperature_in = 7'h58;
      wire CLK_OUT;

      // Shared Digital Pads
      //
      // 0 --> cs
      // 1 --> clk_in
      // 2 <-- data_out
      // 3 <-- clk_out
      // 4 --> data_in
      //
      PDUW0408CDG PDDW0408CDG_u_0 (.I(1'b0), .DS(1'b0), .OEN(1'b1), .PE(1'b1), .IE(1'b1), .PAD(quads[4*k+1]), .C(shared_pad_i[0]));
      PDUW0408CDG PDDW0408CDG_u_1 (.I(1'b0), .DS(1'b0), .OEN(1'b1), .PE(1'b1), .IE(1'b1), .PAD(quads[4*k+3]), .C(shared_pad_i[1]));
      PDUW0408CDG PDDW0408CDG_u_2 (.I(shared_pad_o[2]), .DS(1'b0), .OEN(shared_pad_oen[2]), .PE(shared_pad_pe[2]), .IE(1'b1), .PAD(quads[4*k+0]), .C(shared_pad_i[2]));
      PDUW0408CDG PDDW0408CDG_u_3 (.I(shared_pad_o[3]), .DS(1'b0), .OEN(shared_pad_oen[3]), .PE(shared_pad_pe[3]), .IE(1'b1), .PAD(CLK_OUT), .C(shared_pad_i[3]));
      PDUW0408CDG PDDW0408CDG_u_4 (.I(1'b0), .DS(1'b0), .OEN(1'b1), .PE(1'b1), .IE(1'b1), .PAD(quads[4*k+2]), .C(shared_pad_i[4]));

      wire [11*36-1:0] Registers;

      assign Registers = {Reg11_B35_27    , Reg11_B26_18    , Reg11_B17_9    , Reg11_B8_0,
                          Reg10_B35_27    , Reg10_B26_18    , Reg10_B17_9    , Reg10_B8_0,
                          Reg9_B35_27     , Reg9_B26_18     , Reg9_B17_9     , Reg9_B8_0 ,
                          Reg8_B35_27     , Reg8_B26_18     , Reg8_B17_9     , Reg8_B8_0 ,
                          Reg7_B35_27     , Reg7_B26_18     , Reg7_B17_9     , Reg7_B8_0 ,
                          Reg6_B35_27     , Reg6_B26_18     , Reg6_B17_9     , Reg6_B8_0 ,
                          Reg5_B35_27     , Reg5_B26_18     , Reg5_B17_9     , Reg5_B8_0 ,
                          Reg4_B35_27     , Reg4_B26_18     , Reg4_B17_9     , Reg4_B8_0 ,
                          Reg3_B35_27     , Reg3_B26_18     , Reg3_B17_9     , Reg3_B8_0 ,
                          Reg2_B35_27     , Reg2_B26_18     , Reg2_B17_9     , Reg2_B8_0 ,
                          MUX_Reg01_B35_27, MUX_Reg01_B26_18, MUX_Reg01_B17_9, MUX_Reg01_B8_0
                         };

      always @(posedge eos) begin
        if (Registers === {{4{72'hdeadbeefd_eadbeefde}}, 108'hdeadbeefd_eadbeefde_eadbeefde}) begin
          $display("INFO: Registers of TR number %d are correct.\n", k);
        end else begin
          $display("ERROR: Registers of TR number %d are incorrect!\n", k);
          exit_code = 85;
        end
      end

      Slave_Wrapper Slave_Wrapper_inst (
        // pad input
        .protocol_select_i(protocol_select_i), // 1: RFFE   0: SPI
        .rffe_sclock_i(1'b0),
        .rffe_sdata_i(1'b0),
        .shared_pad_i(shared_pad_i),
        // pad output
        .rffe_sdata_o(),
        .rffe_sdata_oen(),
        .shared_pad_o(shared_pad_o),
        .shared_pad_oen(shared_pad_oen),
        .shared_pad_pe(shared_pad_pe),
        // reg output
        .MUX_Reg01_B8_0(MUX_Reg01_B8_0),
        .MUX_Reg01_B17_9(MUX_Reg01_B17_9),
        .MUX_Reg01_B26_18(MUX_Reg01_B26_18),
        .MUX_Reg01_B35_27(MUX_Reg01_B35_27),
        .Reg2_B8_0(Reg2_B8_0),
        .Reg2_B17_9(Reg2_B17_9),
        .Reg2_B26_18(Reg2_B26_18),
        .Reg2_B35_27(Reg2_B35_27),
        .Reg3_B8_0(Reg3_B8_0),
        .Reg3_B17_9(Reg3_B17_9),
        .Reg3_B26_18(Reg3_B26_18),
        .Reg3_B35_27(Reg3_B35_27),
        .Reg4_B8_0(Reg4_B8_0),
        .Reg4_B17_9(Reg4_B17_9),
        .Reg4_B26_18(Reg4_B26_18),
        .Reg4_B35_27(Reg4_B35_27),
        .Reg5_B8_0(Reg5_B8_0),
        .Reg5_B17_9(Reg5_B17_9),
        .Reg5_B26_18(Reg5_B26_18),
        .Reg5_B35_27(Reg5_B35_27),
        .Reg6_B8_0(Reg6_B8_0),
        .Reg6_B17_9(Reg6_B17_9),
        .Reg6_B26_18(Reg6_B26_18),
        .Reg6_B35_27(Reg6_B35_27),
        .Reg7_B8_0(Reg7_B8_0),
        .Reg7_B17_9(Reg7_B17_9),
        .Reg7_B26_18(Reg7_B26_18),
        .Reg7_B35_27(Reg7_B35_27),
        .Reg8_B8_0(Reg8_B8_0),
        .Reg8_B17_9(Reg8_B17_9),
        .Reg8_B26_18(Reg8_B26_18),
        .Reg8_B35_27(Reg8_B35_27),
        .Reg9_B8_0(Reg9_B8_0),
        .Reg9_B17_9(Reg9_B17_9),
        .Reg9_B26_18(Reg9_B26_18),
        .Reg9_B35_27(Reg9_B35_27),
        .Reg10_B8_0(Reg10_B8_0),
        .Reg10_B17_9(Reg10_B17_9),
        .Reg10_B26_18(Reg10_B26_18),
        .Reg10_B35_27(Reg10_B35_27),
        .Reg11_B8_0(Reg11_B8_0),
        .Reg11_B17_9(Reg11_B17_9),
        .Reg11_B26_18(Reg11_B26_18),
        .Reg11_B35_27(Reg11_B35_27),
        // misc input
        .por_n(quads_pll_lock),
        .RxEn(RxEn),
        .temperature_in(temperature_in)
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
        $fsdbDumpvars();

        $fsdbDumpfile("stimulus.fsdb");
        $fsdbDumpfile("quads.fsdb");
        $fsdbDumpvars(1, tbench.rx, "+fsdbfile+stimulus.fsdb");
        $fsdbDumpvars(1, tbench.rx_n, "+fsdbfile+stimulus.fsdb");
        $fsdbDumpvars(1, tbench.quads, "+fsdbfile+quads.fsdb");
        $dumpports(tbench.mixed_top_inst,"mixed_top.evcd");
        // $dumpports(tbench.mixed_top_inst.controller_inst,"controller.evcd");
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

        checker_interface(signals, 0);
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
        signals_i2c[0] = {29'h0, mixed_top_inst.controller_inst.reset_n, {(SDA === 1'b0)? 1'b0 : 1'b1, (SCL === 1'b0)? 1'b0 : 1'b1}};
        i2c_shadow_interface(signals_i2c);
    end
end

import "DPI-C" context function void trick_box_interface(input int array[]);
import "DPI-C" function void trick_box_eos();
import "DPI-C" function void trick_box_init();
import "DPI-C" function void trick_box_400M_interface();
import "DPI-C" function void params_init(input int array[]);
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

int dummy[1];

always @(posedge bang_clk) begin
  trick_box_interface(dummy);
end

always @(posedge clk_400M) begin
  trick_box_400M_interface();
end

always @(negedge clk_400M_locked) begin
  checker_400M_interface();
end

always @(posedge ser_cdr_clk) begin
  checker_pos_interface({tx});
end

always @(negedge ser_cdr_clk) begin
  checker_neg_interface({tx});
end

export "DPI-C" function drive;
export "DPI-C" function sim_exit;

function void drive(int array [6]);
  clk <= (array[0] & 32'h1);
  if (reset_n) begin
    rx <= ((array[0] >> 2) & 32'h1);
    rx_n <= (!(array[0] >> 2) & 32'h1);
  end else begin
    rx <= 0;
    rx_n <= 1;
  end
endfunction

function void sim_exit(int code);
    $error("%t Test Ended due to DV Error with code:%d!\n",$time, code);
    exit_code = code;
    dv_terminate = 1'b1;
endfunction

always @(posedge dv_terminate or posedge timeout_terminate) begin
    eos = 1;
    #(1ps);
    trick_box_eos();
    i2c_shadow_eos();
    checker_eos();
    if (exit_code) begin
      $display("\n** TEST FAILED **\n");
    end else begin
      $display("\n** TEST PASSED **\n");
    end
    $finish(exit_code);
end

endmodule
