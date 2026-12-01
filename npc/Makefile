VERILATOR_CFLAGS += --cc --exe --build -j 0 --trace-fst --top-module top

PRO_PATH = $(filter-out $@,$(MAKECMDGOALS))

MAIN_CPP = $(firstword $(wildcard $(PRO_PATH)/main.cpp $(PRO_PATH)/csrc/main.cpp))

V_FILES = $(wildcard $(PRO_PATH)/*.v $(PRO_PATH)/vsrc/*.v)

run:
	$(call git_commit, "sim RTL")
	verilator $(VERILATOR_CFLAGS) $(MAIN_CPP) $(V_FILES)
	./obj_dir/Vtop
	gtkwave ./obj_dir/wave.fst

%:
	@:

include ../Makefile
