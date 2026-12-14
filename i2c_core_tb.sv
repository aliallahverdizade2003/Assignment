`timescale 1ns/1fs

module i2c_core_tb;

    bit clk = 0;
    bit reset_n = 0;
    bit [9:0] baud_div = 19;
    bit [7:0] tx_data = 0;
    bit clear_ack = 0;
    bit clear_tx_overrun = 0;
    bit clear_rx_overrun = 0;
    bit clear_tx_interrupt = 0;
    bit clear_rx_interrupt = 0;
    bit clear_stop_bit_error = 0;
    bit select = 1;
    bit tx_rx_n = 1;
    bit interrupt_en = 1;
    bit master_slave_n = 1;
    bit baud_updated = 0;
    bit data_updated = 0;
    bit rx_data_read = 0;
    bit hold_line_rx_mode = 0;
    bit hold_line_release_n = 0;
    bit receive_mode_ack = 0;
    bit peer_sda_low = 0;
    bit peer_scl_low = 0;

    wire [7:0] rx_data;
    wire ack;
    wire tx_overrun;
    wire rx_overrun;
    wire tx_interrupt;
    wire rx_interrupt;
    wire ready;
    wire rxbuf_sample;
    wire stop_bit_error;
    wire busy;
    wire scl_out_n;
    wire sda_out_n;
    wire scl_in = !scl_out_n && !peer_scl_low;
    wire sda_in = !sda_out_n && !peer_sda_low;

    int unsigned received_bytes = 0;
    logic [7:0] last_received;

    i2c_hw_core dut (.*);
    i2c_core_shadow_monitor shadow (.*);

    always #5ns clk = ~clk;

    always @(posedge clk) begin
        if (reset_n && rxbuf_sample) begin
            received_bytes++;
            last_received = rx_data;
        end
    end

    task automatic reset_core();
        reset_n = 0;
        repeat (3) @(negedge clk);
        reset_n = 1;
        repeat (2) @(negedge clk);
    endtask

    task automatic transmit(input logic [7:0] data, input bit peer_ack);
        tx_data = data;
        data_updated = 1;
        @(negedge clk);
        data_updated = 0;

        wait (scl_in && sda_out_n);
        for (int i = 7; i >= 0; i--) begin
            @(negedge scl_in);
            @(posedge scl_in);
            if (sda_in !== data[i])
                $fatal(1, "TX byte %02h bit %0d was %b", data, i, sda_in);
        end

        @(negedge scl_in);
        peer_sda_low = peer_ack;
        @(posedge scl_in);
        @(negedge scl_in);
        peer_sda_low = 0;

        wait (tx_interrupt);
        @(negedge clk);
        if (ack !== peer_ack || busy)
            $fatal(1, "TX ACK or completion mismatch for %02h", data);

        clear_ack = 1;
        clear_tx_interrupt = 1;
        @(negedge clk);
        clear_ack = 0;
        clear_tx_interrupt = 0;
        if (ack || tx_interrupt)
            $fatal(1, "TX status did not clear");

        repeat (25) @(negedge clk);
    endtask

    task automatic receive_byte(input logic [7:0] data, input bit send_nack);
        int unsigned before_rx = received_bytes;
        receive_mode_ack = send_nack;
        hold_line_rx_mode = 1;
        peer_sda_low = 1;

        wait (busy);
        @(negedge clk);
        hold_line_rx_mode = 0;

        for (int i = 7; i >= 0; i--) begin
            @(negedge scl_in);
            peer_sda_low = !data[i];
            @(posedge scl_in);
        end

        @(negedge scl_in);
        peer_sda_low = 0;
        @(posedge scl_in);
        #1ns;
        if (sda_in !== send_nack)
            $fatal(1, "RX ACK or NACK mismatch for %02h", data);

        wait (rx_interrupt);
        @(negedge clk);
        if (received_bytes != before_rx + 1 || last_received !== data || busy)
            $fatal(1, "RX expected %02h, observed %02h with %0d samples",
                   data, last_received, received_bytes - before_rx);

        clear_rx_interrupt = 1;
        @(negedge clk);
        clear_rx_interrupt = 0;
        if (rx_interrupt)
            $fatal(1, "RX interrupt did not clear");

        repeat (25) @(negedge clk);
    endtask

    initial begin
        reset_core();
        transmit(8'ha6, 1);
        transmit(8'h59, 0);

        select = 0;
        data_updated = 1;
        repeat (2) @(negedge clk);
        data_updated = 0;
        if (!tx_overrun)
            $fatal(1, "Expected TX overrun");
        clear_tx_overrun = 1;
        @(negedge clk);
        clear_tx_overrun = 0;
        if (tx_overrun)
            $fatal(1, "TX overrun did not clear");

        select = 1;
        tx_rx_n = 0;
        reset_core();
        receive_byte(8'h96, 0);
        receive_byte(8'h69, 1);
        if (!rx_overrun)
            $fatal(1, "Expected RX overrun");
        rx_data_read = 1;
        clear_rx_overrun = 1;
        @(negedge clk);
        rx_data_read = 0;
        clear_rx_overrun = 0;
        if (rx_overrun)
            $fatal(1, "RX overrun did not clear");

        select = 0;
        reset_core();
        peer_sda_low = 1;
        @(negedge clk);
        if (stop_bit_error)
            $fatal(1, "Unexpected stop-bit error on first START");
        peer_scl_low = 1;
        peer_sda_low = 0;
        @(negedge clk);
        peer_scl_low = 0;
        peer_sda_low = 1;
        @(negedge clk);
        if (!stop_bit_error)
            $fatal(1, "Expected stop-bit error on second START");
        #1ns reset_n = 0;
        #1ns;
        if ({ack, tx_overrun, rx_overrun, tx_interrupt, rx_interrupt, ready,
             rxbuf_sample, stop_bit_error, busy, scl_out_n, sda_out_n, rx_data} !== '0)
            $fatal(1, "Asynchronous reset did not clear core outputs");
        peer_sda_low = 0;
        #1ns reset_n = 1;
        repeat (2) @(negedge clk);

        if (shadow.checked_cycles == 0)
            $fatal(1, "No I2C core shadow checks ran");

        $display("I2C core directed tests passed");
        $finish;
    end

    initial begin
        #100us;
        $fatal(1, "I2C core test timed out");
    end

endmodule
