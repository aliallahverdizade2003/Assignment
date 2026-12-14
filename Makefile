VERILATOR ?= verilator
BUILD_DIR ?= build
JOBS ?= 2
TOP = i2c_core_tb
RTL = i2c_hw_core.v i2c_core_shadow_monitor.sv
CPP = i2c_core_shadow_model.cc i2c_core_shadow_dpi.cc

.PHONY: test clean

test: $(BUILD_DIR)/V$(TOP)
	$(BUILD_DIR)/V$(TOP)

$(BUILD_DIR)/V$(TOP): $(TOP).sv $(RTL) $(CPP) i2c_core_shadow_model.hh Makefile
	$(VERILATOR) --binary --timing -j $(JOBS) -Wno-fatal --top-module $(TOP) --Mdir $(BUILD_DIR) $(TOP).sv $(RTL) $(CPP)

clean:
	rm -rf -- $(BUILD_DIR)
