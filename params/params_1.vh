// Auto-generated Verilog header from per-quad configuration
// QUAD_COUNT = 8
// Order: {QUAD7, QUAD6, ..., QUAD1, QUAD0}  (MSB to LSB)

    localparam [31:0] Cs_Activated_Delay = {4'b0101, 4'b1010, 4'b0101, 4'b1010, 4'b0101, 4'b1010, 4'b0101, 4'b1010};
    localparam [31:0] Pads_driving_strength = {4'b0101, 4'b1010, 4'b0101, 4'b1010, 4'b0101, 4'b1010, 4'b0101, 4'b1010};
    localparam [79:0] Output_phase = {10'b0101010101, 10'b1010101010, 10'b0101010101, 10'b1010101010, 10'b0101010101, 10'b1010101010, 10'b0101010101, 10'b1010101010};
    localparam [79:0] Input_phase = {10'b0000001111, 10'b0000001110, 10'b0000001101, 10'b0000001100, 10'b0000001011, 10'b0000001010, 10'b0000001001, 10'b0000001000};
    localparam [63:0] SPI_clkDiv = {8'b01010101, 8'b10101010, 8'b01010101, 8'b10101010, 8'b01010101, 8'b10101010, 8'b01010101, 8'b10101010};
    localparam [7:0] Cs_Active_Level = {1'b0, 1'b1, 1'b0, 1'b1, 1'b0, 1'b1, 1'b0, 1'b1};
    localparam [55:0] Byte_num = {7'b0010101, 7'b0101010, 7'b0010101, 7'b0101010, 7'b0010101, 7'b0101010, 7'b0010101, 7'b0101010};
    localparam [7:0] SPI_clkInv = {1'b0, 1'b1, 1'b0, 1'b1, 1'b0, 1'b1, 1'b0, 1'b1};
    localparam [15:0] Mode = {2'b00, 2'b00, 2'b00, 2'b00, 2'b00, 2'b00, 2'b00, 2'b00};
    localparam [7:0] OE = {1'b0, 1'b0, 1'b0, 1'b0, 1'b0, 1'b0, 1'b0, 1'b0};
    localparam [0:0] Clock_driving_strength = {1'b1};
    localparam [1:0] Debug_select = {2'b00};
    localparam [4:0] Reserved = {5'b01010};
    localparam [15:0] checksum = 16'h1996;
