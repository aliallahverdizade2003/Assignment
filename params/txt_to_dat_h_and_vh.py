import sys, math

MAGIC = 0x85

def write_bytes_to_file(current_init, num_bytes, file):
  bits = current_init
  for byte_idx in range(num_bytes):
      start_bit = byte_idx * 8
      end_bit = start_bit + 7
      byte_bits = bits[start_bit:min(end_bit + 1, len(bits))]

      if (len(byte_bits) > 0) and (len(byte_bits) < 8):
        print(f"Warning: uncomplete byte = {len(byte_bits)}")
        byte_bits = byte_bits + (7 - len(byte_bits)) * "0"

      byte_bits = byte_bits[::-1]  # reverse to make [7:0] order correct
      byte_value = int(byte_bits, 2)
      file.write(f"{byte_value:02X}\n")

def accumulate_to_checksum(current_init, num_bytes, checksum):
  bits = current_init
  for byte_idx in range(num_bytes):
      start_bit = byte_idx * 8
      end_bit = start_bit + 7
      byte_bits = bits[start_bit:min(end_bit + 1, len(bits))]

      if (len(byte_bits) > 0) and (len(byte_bits) < 8):
        print(f"Warning: uncomplete byte = {len(byte_bits)}")
        byte_bits = byte_bits + (7 - len(byte_bits)) * "0"

      byte_bits = byte_bits[::-1]  # reverse to make [7:0] order correct
      byte_value = int(byte_bits, 2)
      checksum += byte_value
  return checksum

def convert_txt_to_dat(input_file: str, output_file: str, quad_count: int = 8):
    """
    Convert per-quad text config to .dat file: 5 lines per quad, 1 byte (2 hex digits) per line.

    Bit order (LSB to MSB):
        [0]     OE
        [2:1]   Mode
        [3]     SPI_clkInv
        [10:4]  Byte_num
        [11]    Cs_Active_Level
        [19:12] SPI_clkDiv
        [29:20] Input_phase
        [39:30] Output_phase
        [43:40] Pads_driving_strength
        [47:44] Cs_Activated_Delay
        ------------ Independent Part ------------
        [0] Clock_driving_strength
        [2:1] Debug_select
        [7:3] Reserved
    """
    bit_ranges = {
        "OE":                     (0,  0),
        "Mode":                   (2,  1),
        "SPI_clkInv":             (3,  3),
        "Byte_num":               (10, 4),
        "Cs_Active_Level":        (11, 11),
        "SPI_clkDiv":             (19, 12),
        "Input_phase":            (29, 20),
        "Output_phase":           (39, 30),
        "Pads_driving_strength":  (43, 40),
        "Cs_Activated_Delay":     (47, 44),
    }
    independent_bit_ranges = {
        "Clock_driving_strength": (0, 0),
        "Debug_select":           (2, 1),
        "Reserved" :              (7, 3),
    }

    expected_widths = {name: (high - low + 1) for name, (high, low) in bit_ranges.items()}
    expected_widths_independent = {name: (high - low + 1) for name, (high, low) in independent_bit_ranges.items()}

    sum_widths = sum(expected_widths.values())
    sum_widths_independent = sum(expected_widths_independent.values())

    num_bytes_quad = math.ceil(sum_widths / 8)
    num_bytes_independent = math.ceil(sum_widths_independent / 8)

    checksum = MAGIC

    with open(input_file, "r") as f, open(output_file, "w") as o:
        o.write(f"{MAGIC:02X}\n")
        quad_index = 0
        quad_part_or_independent_n = True
        current_init = "0" * sum_widths  # bit 0 = LSB, bit 71 = MSB

        for line_num, raw_line in enumerate(f, 1):
            line = raw_line.strip()
            if not line:
                continue

            if line.lower() == "end":
              if quad_part_or_independent_n:
                  # Extract num_bytes_quad bytes, from low to high (byte 0 = bits 7:0, byte 1 = 15:8, etc.)
                  write_bytes_to_file(current_init, num_bytes_quad, o)
                  checksum = accumulate_to_checksum(current_init, num_bytes_quad, checksum)

                  quad_index += 1
                  if quad_index >= quad_count:
                      print(f"Success: All {quad_count} quads written byte-by-byte to '{output_file}'")
                      quad_part_or_independent_n = False
                      current_init = "0" * sum_widths_independent
                      continue

                  current_init = "0" * sum_widths
                  continue
              else:
                  write_bytes_to_file(current_init, num_bytes_independent, o)
                  checksum = accumulate_to_checksum(current_init, num_bytes_independent, checksum)
                  print(f"Success: Independent bytes {num_bytes_independent} written byte-by-byte to '{output_file}'")
                  checksum_low_byte = checksum & 0xff
                  checksum_high_byte = (checksum >> 8) & 0xff
                  o.write(f"{checksum_low_byte:02X}\n")
                  o.write(f"{checksum_high_byte:02X}\n")
                  print(f"Success: 2-byte checksum is written byte-by-byte to '{output_file}'")
                  return checksum

            parts = line.split()
            if len(parts) != 3:
                continue

            name, width_str, bin_val = parts

            try:
                width = int(width_str)
            except ValueError:
                print(f"Error (line {line_num}): Invalid width")
                exit(1)

            bin_val = bin_val.zfill(width)

            if name in bit_ranges:
              if width != expected_widths[name]:
                print(f"Error (Quad {quad_index}): {name} width mismatch")
                exit(1)

              high_bit, low_bit = bit_ranges[name]

            elif name in independent_bit_ranges:
              if width != expected_widths_independent[name]:
                print(f"Error (Independent): {name} width mismatch")
                exit(1)

              high_bit, low_bit = independent_bit_ranges[name]

            else:
                print(f"Error (Quad {quad_index}): Unknown parameter '{name}'")
                exit(1)

            init_list = list(current_init)
            for i in range(width):
                pos = high_bit - i
                init_list[pos] = bin_val[i]  # bin_val[0] = MSB of field → highest bit
            current_init = "".join(init_list)

        print("Warning: EOF without final 'end' — last quad not written.")

    print(f"Generated '{output_file}' with {quad_index} quad(s), 5 bytes per quad.")

def file_h(input_file, output_file):
    with open(input_file, "r") as f , open(output_file , "w") as o:
        o.write("\nuint8_t a[512] = {\n")
        for line in f :
            o.write("\t0x")
            o.write(line.strip())
            o.write(",\n")
        o.write("};\n")

def convert_txt_to_vh(input_file, output_file, checksum, quad_count=8):
    """
    Convert a text file with one configuration block per QUAD (0 to 7)
    into a Verilog header with concatenated localparams in binary format.

    Each block represents one QUAD, in order from QUAD 0 to QUAD 7.
    Output concatenates as: {QUAD7, QUAD6, ..., QUAD0}  -> MSB to LSB
    """
    # Fixed mapping: parameter name → bits per quad
    param_bits = {
        'Cs_Activated_Delay':    4,
        'Pads_driving_strength': 4,
        'Output_phase':     10,
        'Input_phase':      10,
        'SPI_clkDiv':       8,
        'Cs_Active_Level':  1,
        'Byte_num':         7,
        'SPI_clkInv':       1,
        'Mode':             2,
        'OE':               1,
    }

    independent_bits = {
        "Clock_driving_strength": 1,
        "Debug_select":           2,
        "Reserved" :              5,
    }

    # List to hold values for each quad (index 0 = QUAD 0)
    quad_values = [{} for _ in range(quad_count)] + [{}] # for independent bits

    current_quad = 0
    with open(input_file, 'r') as f:
        quad_part_or_independent_n = True

        for line in f:
            line = line.strip()
            if not line:
                continue
            if line == 'end':
                current_quad += 1
                if current_quad == quad_count:
                    quad_part_or_independent_n = False
                continue

            parts = line.split()
            if len(parts) != 3:
                continue  # skip invalid

            name, width_str, bin_val = parts
            try:
                width = int(width_str)
            except ValueError:
                continue

            if name in param_bits:
              expected_width = param_bits[name]
            elif name in independent_bits:
              expected_width = independent_bits[name]
            else:
              continue

            if width != expected_width:
                print(f"Warning: {name} width {width} != expected {expected_width}")

            # Pad binary string to full width (left-pad with 0s)
            bin_val = bin_val.zfill(expected_width)

            if quad_part_or_independent_n:
              if current_quad < quad_count:
                  quad_values[current_quad][name] = bin_val
            else:
              quad_values[quad_count][name] = bin_val

    if current_quad < (quad_count + 1):
        raise ValueError(f"Only {current_quad} quads found, expected {quad_count}")

    # Now build the concatenated localparams
    with open(output_file, 'w') as f:
        f.write("// Auto-generated Verilog header from per-quad configuration\n")
        f.write(f"// QUAD_COUNT = {quad_count}\n")
        f.write("// Order: {QUAD7, QUAD6, ..., QUAD1, QUAD0}  (MSB to LSB)\n\n")

        for name, bits_per_quad in param_bits.items():
            total_bits = bits_per_quad * quad_count
            # Collect values from QUAD7 down to QUAD0
            values = []
            for q in range(quad_count - 1, -1, -1):  # 7 -> 0
                bin_str = quad_values[q].get(name, '0' * bits_per_quad)
                # Ensure correct width
                bin_str = bin_str.zfill(bits_per_quad)
                values.append(f"{bits_per_quad}'b{bin_str}")

            concat = "{" + ", ".join(values) + "}"
            f.write(f"    localparam [{total_bits-1}:0] {name} = {concat};\n")

        for name, bit_num in independent_bits.items():
            bin_str = quad_values[quad_count].get(name, '0' * bit_num)
            bin_str = bin_str.zfill(bit_num)
            values = "{" + f"{bit_num}'b{bin_str}" + "}"
            f.write(f"    localparam [{bit_num-1}:0] {name} = {values};\n")

        f.write(f"    localparam [15:0] checksum = 16'h{checksum:04X};\n")

    print(f"Verilog header successfully written to {output_file}")

if __name__ == '__main__':
    checksum = convert_txt_to_dat('params_0.txt', 'params_0.dat')
    file_h('params_0.dat', 'params_0.h')
    convert_txt_to_vh('params_0.txt', 'params_0.vh', checksum)
    checksum = convert_txt_to_dat('params_1.txt', 'params_1.dat')
    convert_txt_to_vh('params_1.txt', 'params_1.vh', checksum)
    checksum = convert_txt_to_dat('params_2.txt', 'params_2.dat')
    convert_txt_to_vh('params_2.txt', 'params_2.vh', checksum)
    checksum = convert_txt_to_dat('params_3.txt', 'params_3.dat')
    convert_txt_to_vh('params_3.txt', 'params_3.vh', checksum)
    checksum = convert_txt_to_dat('params_4.txt', 'params_4.dat')
    convert_txt_to_vh('params_4.txt', 'params_4.vh', checksum)
    checksum = convert_txt_to_dat('params_5.txt', 'params_5.dat')
    convert_txt_to_vh('params_5.txt', 'params_5.vh', checksum)
    checksum = convert_txt_to_dat('params_6.txt', 'params_6.dat')
    convert_txt_to_vh('params_6.txt', 'params_6.vh', checksum)
    checksum = convert_txt_to_dat('params_7.txt', 'params_7.dat')
    convert_txt_to_vh('params_7.txt', 'params_7.vh', checksum)
    checksum = convert_txt_to_dat('params_rffe.txt', 'params_rffe.dat')
    convert_txt_to_vh('params_rffe.txt', 'params_rffe.vh', checksum)
    checksum = convert_txt_to_dat('params_rffe_chain.txt', 'params_rffe_chain.dat')
    convert_txt_to_vh('params_rffe_chain.txt', 'params_rffe_chain.vh', checksum)
    print("done!")
