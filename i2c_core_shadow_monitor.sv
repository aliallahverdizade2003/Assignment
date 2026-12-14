`timescale 1ns/1fs

module i2c_core_shadow_monitor (
    input wire       clk,
    input wire       reset_n,
    input wire [9:0] baud_div,
    input wire [7:0] tx_data,
    input wire [7:0] rx_data,
    input wire       clear_ack,
    input wire       clear_tx_overrun,
    input wire       clear_rx_overrun,
    input wire       clear_tx_interrupt,
    input wire       clear_rx_interrupt,
    input wire       clear_stop_bit_error,
    input wire       ack,
    input wire       tx_overrun,
    input wire       rx_overrun,
    input wire       tx_interrupt,
    input wire       rx_interrupt,
    input wire       ready,
    input wire       rxbuf_sample,
    input wire       stop_bit_error,
    input wire       busy,
    input wire       select,
    input wire       tx_rx_n,
    input wire       interrupt_en,
    input wire       master_slave_n,
    input wire       baud_updated,
    input wire       data_updated,
    input wire       rx_data_read,
    input wire       hold_line_rx_mode,
    input wire       hold_line_release_n,
    input wire       receive_mode_ack,
    input wire       scl_in,
    input wire       sda_in,
    input wire       scl_out_n,
    input wire       sda_out_n
);

    import "DPI-C" function chandle i2c_core_shadow_init();
    import "DPI-C" function void i2c_core_shadow_reset(input chandle handle);
    import "DPI-C" function int i2c_core_shadow_interface(
        input chandle handle,
        input int unsigned baud_and_data,
        input int unsigned controls,
        input int unsigned outputs
    );
    import "DPI-C" function void i2c_core_shadow_eos(input chandle handle);

    wire [17:0] controls = {
        clear_ack, clear_tx_overrun, clear_rx_overrun, clear_tx_interrupt,
        clear_rx_interrupt, clear_stop_bit_error, select, tx_rx_n, interrupt_en,
        master_slave_n, baud_updated, data_updated, rx_data_read, hold_line_rx_mode,
        hold_line_release_n, receive_mode_ack, scl_in, sda_in
    };
    wire [18:0] outputs = {
        rx_data, ack, tx_overrun, rx_overrun, tx_interrupt, rx_interrupt, ready,
        rxbuf_sample, stop_bit_error, busy, scl_out_n, sda_out_n
    };

    chandle model = null;
    longint unsigned checked_cycles = 0;

    always @(posedge clk or negedge reset_n) begin
        if (reset_n === 1'b0) begin
            if (model == null)
                model = i2c_core_shadow_init();
            i2c_core_shadow_reset(model);
        end else if (model != null) begin
            if ($isunknown({reset_n, baud_div, tx_data, controls, outputs}))
                $fatal(1, "%m at %0t: I2C core port contains X or Z", $time);

            if (i2c_core_shadow_interface(model, {14'b0, baud_div, tx_data},
                                         {14'b0, controls}, {13'b0, outputs}) != 0)
                $fatal(1, "%m at %0t: I2C shadow mismatch on cycle %0d",
                       $time, checked_cycles + 1);
            checked_cycles++;
        end
    end

    final begin
        if (model != null)
            i2c_core_shadow_eos(model);
        $display("%m: I2C core shadow checked %0d active clock edges", checked_cycles);
    end

endmodule
