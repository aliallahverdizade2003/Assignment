`timescale 1ns/1fs

module tbench;

    parameter real clk10x_FREQ = 500_000_000;
    localparam time CLK_2M_PERIOD = 500ns;
    localparam realtime CLK_400M_PERIOD = 2.5ns;
    localparam int unsigned DEFAULT_RUN_NS = 30_000_000;
    localparam int QUAD_COUNT = 8;

    reg por_n = 0;
    reg clk_2M = 0;
    reg clk_400M = 0;
    reg rx = 0;
    wire clk_2M_en_BAR;
    wire tx;
    wire des_cdr_clk;
    wire ser_cdr_clk;
    wire lock;
    wire SDA;
    wire SCL;

    pullup (SDA);
    pullup (SCL);

    initial #10000 por_n = 1'b1;

    always #(CLK_2M_PERIOD / 2)
        if (!clk_2M_en_BAR)
            clk_2M = ~clk_2M;

    always #(CLK_400M_PERIOD / 2)
        clk_400M = ~clk_400M;

    cdr #(.FREQ_MHZ(clk10x_FREQ)) cdr_inst_0 (
        .stream_lane(rx),
        .clock(des_cdr_clk),
        .data()
    );

    cdr #(.FREQ_MHZ(clk10x_FREQ)) cdr_inst_1 (
        .stream_lane(tx),
        .clock(ser_cdr_clk),
        .data()
    );

    mixed_top #(.QUAD_COUNT(QUAD_COUNT)) mixed_top_inst (
        .SCL(SCL),
        .SDA(SDA),
        .clk_2M(clk_2M),
        .clk_2M_en_BAR(clk_2M_en_BAR),
        .clk_i2c_select(1'b1),
        .quads(),
        .rx_clk_out(),
        .lock(lock),
        .pull_up_control(1'b1),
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

`define I2C_CORE mixed_top_inst.controller_inst.i2c_hw_core_int

    i2c_core_shadow_monitor shadow (
        .clk(`I2C_CORE.clk),
        .reset_n(`I2C_CORE.reset_n),
        .baud_div(`I2C_CORE.baud_div),
        .tx_data(`I2C_CORE.tx_data),
        .rx_data(`I2C_CORE.rx_data),
        .clear_ack(`I2C_CORE.clear_ack),
        .clear_tx_overrun(`I2C_CORE.clear_tx_overrun),
        .clear_rx_overrun(`I2C_CORE.clear_rx_overrun),
        .clear_tx_interrupt(`I2C_CORE.clear_tx_interrupt),
        .clear_rx_interrupt(`I2C_CORE.clear_rx_interrupt),
        .clear_stop_bit_error(`I2C_CORE.clear_stop_bit_error),
        .ack(`I2C_CORE.ack),
        .tx_overrun(`I2C_CORE.tx_overrun),
        .rx_overrun(`I2C_CORE.rx_overrun),
        .tx_interrupt(`I2C_CORE.tx_interrupt),
        .rx_interrupt(`I2C_CORE.rx_interrupt),
        .ready(`I2C_CORE.ready),
        .rxbuf_sample(`I2C_CORE.rxbuf_sample),
        .stop_bit_error(`I2C_CORE.stop_bit_error),
        .busy(`I2C_CORE.busy),
        .select(`I2C_CORE.select),
        .tx_rx_n(`I2C_CORE.tx_rx_n),
        .interrupt_en(`I2C_CORE.interrupt_en),
        .master_slave_n(`I2C_CORE.master_slave_n),
        .baud_updated(`I2C_CORE.baud_updated),
        .data_updated(`I2C_CORE.data_updated),
        .rx_data_read(`I2C_CORE.rx_data_read),
        .hold_line_rx_mode(`I2C_CORE.hold_line_rx_mode),
        .hold_line_release_n(`I2C_CORE.hold_line_release_n),
        .receive_mode_ack(`I2C_CORE.receive_mode_ack),
        .scl_in(`I2C_CORE.scl_in),
        .sda_in(`I2C_CORE.sda_in),
        .scl_out_n(`I2C_CORE.scl_out_n),
        .sda_out_n(`I2C_CORE.sda_out_n)
    );

`undef I2C_CORE

    export "DPI-C" function sim_exit;

    function void sim_exit(int code);
        if (code != 0)
            $fatal(1, "%t Test failed with code %0d", $time, code);
        if (shadow.checked_cycles == 0)
            $fatal(1, "%t No active I2C core clock edges were checked", $time);
        $finish;
    endfunction

    initial begin
        int unsigned run_ns = DEFAULT_RUN_NS;
        int fsdb = 0;
        int vcd = 0;

        $timeformat(-9, 0, " ns", 0);
        void'($value$plusargs("I2C_CORE_RUN_NS=%d", run_ns));
        void'($value$plusargs("FSDB=%b", fsdb));
        void'($value$plusargs("VCD=%b", vcd));

        if (fsdb != 0) begin
`ifdef I2C_CORE_FSDB
            $fsdbDumpfile("dump.fsdb");
            $fsdbDumpvars();
`else
            $fatal(1, "Compile with I2C_CORE_FSDB and a simulator with FSDB support");
`endif
        end else if (vcd != 0) begin
            $dumpfile("dump.vcd");
            $dumpvars;
        end

        #(run_ns * 1ns);
        sim_exit(0);
    end

endmodule
