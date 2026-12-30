##
#  Copyright 2023,2024 Commissariat a l'Energie Atomique et aux Energies Alternatives (CEA)
#  Copyright 2025 Univ. Grenoble Alpes, Inria, TIMA Laboratory
#
#  SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1
##
##
#  Author     : Cesar Fuguet
#  Date       : October, 2024
#  Description: HPDCACHE Test Makefile
##
-include user_conf.mk

ifndef SYSTEMC_LIBDIR
$(error "SYSTEMC_LIBDIR not defined")
endif

TB_DIR              := $(shell dirname $(realpath $(firstword $(MAKEFILE_LIST))))
HPDCACHE_DIR        ?= $(TB_DIR)/../..
MINIZ_DIR           := $(TB_DIR)/thirdparty/miniz
VERILATOR           ?= verilator
VERILATOR_COV       ?= verilator_coverage
TOUCH               := touch
RM                  := rm -f
MKDIR               := mkdir -p
GDB                 := gdb
ECHO                := echo
SCANLOG             := $(TB_DIR)/scripts/scan_logs.pl -listwarnings -listerrors
SHELL               := bash

Q                   ?= @
NTRANSACTIONS       ?= $(if $(filter from_trace,$(SEQUENCE)),-1,10000)
TIMEOUT             ?= $$(( $(NTRANSACTIONS)*1000 ))
SEQUENCE            ?= random
LOG_LEVEL           ?= 1
SEED                ?= 1234
ERROR_LIMIT         ?= 0
NTESTS              ?= 128
TRACE               ?= 0
TRACE_SEQ_FILE      ?=
MEM_DELAY_PROFILE   ?=
MEM_READ_ADDRESS_DELAY  ?=
MEM_READ_DATA_DELAY     ?=
MEM_WRITE_ADDRESS_DELAY ?=
MEM_WRITE_DATA_DELAY    ?=
MEM_WRITE_ACK_DELAY     ?=
CONFIG              ?= configs/default_config.mk

BUILD_DIR           := $(TB_DIR)/build
LOG_DIR             := $(TB_DIR)/logs
COV_DIR             := $(TB_DIR)/coverage
COV_HTML_DIR        := $(TB_DIR)/coverage_html
VERILATE_LOG        := $(BUILD_DIR)/verilate.log
BUILD_LOG           := $(BUILD_DIR)/build.log
TRACE_LOG_SUFFIX     = $(if $(TRACE_SEQ_FILE),_$(notdir $(TRACE_SEQ_FILE:.bin.gz=)))
LOG_SUFFIX           = $(if $(filter from_trace,$(SEQUENCE)),$(TRACE_LOG_SUFFIX))
RUN_LOG             ?= $(LOG_DIR)/run_$(SEQUENCE)_$(SEED)$(LOG_SUFFIX).log
TRACE_FILE          ?= $(LOG_DIR)/run_$(SEQUENCE)_$(SEED)$(LOG_SUFFIX).vcd
COV_FILE            ?= $(COV_DIR)/cov_$(SEQUENCE)_$(SEED)$(LOG_SUFFIX).dat
COV_MERGEFILE       ?= $(COV_DIR)/cov_result.dat
CONFIG_NAME          = $(notdir $(basename $(CONFIG)))
DATE_TIME           ?= $(shell date "+%Y_%m_%d-%H%M")

export CXX             := $(CXX)
export LINK            := $(CXX)
export CC              := $(CC)
export PERL5LIB        := $(TB_DIR)/scripts/perl5

CONF_DEFINES =

include $(CONFIG)
include rtl_conf.mk

CONF_HPDCACHE_DPI ?= $(CONF_HPDCACHE_ECC_ENABLE)

CONF_HPDCACHE_TEST_FAULT_INJ        ?= 0
CONF_HPDCACHE_TEST_DOUBLE_FAULT_INJ ?= 0
CONF_HPDCACHE_TEST_FAULT_INJ_DIR    ?= 0
ifeq ($(CONF_HPDCACHE_TEST_DOUBLE_FAULT_INJ),1)
  CONF_DEFINES += -DCONF_HPDCACHE_TEST_FAULT_INJ=1
  CONF_DEFINES += -DCONF_HPDCACHE_TEST_FAULT_INJ_DIR=$(CONF_HPDCACHE_TEST_FAULT_INJ_DIR)
  CONF_DEFINES += -DCONF_HPDCACHE_TEST_DOUBLE_FAULT_INJ=1
else
  ifeq ($(CONF_HPDCACHE_TEST_FAULT_INJ),1)
    CONF_DEFINES += -DCONF_HPDCACHE_TEST_FAULT_INJ=1
    CONF_DEFINES += -DCONF_HPDCACHE_TEST_FAULT_INJ_DIR=$(CONF_HPDCACHE_TEST_FAULT_INJ_DIR)
    CONF_DEFINES += -DCONF_HPDCACHE_TEST_DOUBLE_FAULT_INJ=0
  endif
endif

USER_CPPFLAGS       += -I$(TB_DIR)/include \
                       -I$(TB_DIR)/sc_verif_lib/include \
                       -I$(TB_DIR)/sc_verif_lib/modules/generic_cache/include \
                       -I$(TB_DIR)/sc_verif_lib/modules/mem_model/include \
                       $(if $(SYSTEMC_INCLUDE),-I$(SYSTEMC_INCLUDE)) \
                       -I$(MINIZ_DIR) \
                       -DDEBUG_HPDCACHE_TEST_SCOREBOARD=1 \
                       -DDEBUG_HPDCACHE_TEST_MEM_RESP_MODEL=1 \
                       $(if $(filter 1,$(CONF_HPDCACHE_DPI)),-DHPDCACHE_DPI_ON=1) \
                       $(if $(filter 1,$(DEBUG)),-DDEBUG) \
                       $(CONF_DEFINES)

ifdef CREATE_FILE
USER_CPPFLAGS       += -DCREATE_FILE=1
endif

VERILATOR_FLAGS     += -Wall -Wno-fatal \
                       -Werror-PINMISSING \
                       -Werror-IMPLICIT \
                       -Werror-UNDRIVEN \
                       -Werror-MULTIDRIVEN \
                       -Wno-PINCONNECTEMPTY \
                       --report-unoptflat \
                       --pins-bv 2 \
                       $(if $(filter 1,$(CONF_HPDCACHE_DPI)),-DHPDCACHE_DPI_ON=1) \
                       -O3 -I$(HPDCACHE_DIR)/rtl/src \
                       --x-assign unique --x-initial unique

ifneq ($(DISABLE_TRACE),1)
VERILATOR_FLAGS += --trace --trace-structs
endif

ifneq ($(DISABLE_ASSERT),1)
VERILATOR_FLAGS += --assert
endif

ifeq ($(PROF),1)
VERILATOR_FLAGS += --prof-cfuncs -CFLAGS "-g -pg"
else
VERILATOR_FLAGS += -CFLAGS "-O3"
endif

ifeq ($(COV),1)
$(shell mkdir -p $(COV_DIR))
VERILATOR_FLAGS += --coverage
else
endif

VERILATOR_FLAGS     += $(CONF_DEFINES)

VERILATOR_MAKEFLAGS += USER_CPPFLAGS="$(USER_CPPFLAGS)" \
                       USER_LDFLAGS="-Wl,-rpath,$(SYSTEMC_LIBDIR)"




VERILATOR_RUNFLAGS  += +verilator+seed+$(SEED) \
                       +verilator+rand+reset+1 \
                       +verilator+error+limit+50 \
                       -m $(TIMEOUT) \
                       -n $(NTRANSACTIONS) \
                       $(if $(filter from_trace,$(SEQUENCE)),-f $(TRACE_SEQ_FILE)) \
                       -s $(SEQUENCE) \
                       -l $(LOG_LEVEL) \
                       -r $(SEED) \
                       -e $(ERROR_LIMIT) \
                       $(if $(MEM_DELAY_PROFILE),+mem-delay-profile=$(MEM_DELAY_PROFILE)) \
                       $(if $(MEM_READ_ADDRESS_DELAY),+mem-read-address-delay=$(MEM_READ_ADDRESS_DELAY)) \
                       $(if $(MEM_READ_DATA_DELAY),+mem-read-data-delay=$(MEM_READ_DATA_DELAY)) \
                       $(if $(MEM_WRITE_ADDRESS_DELAY),+mem-write-address-delay=$(MEM_WRITE_ADDRESS_DELAY)) \
                       $(if $(MEM_WRITE_DATA_DELAY),+mem-write-data-delay=$(MEM_WRITE_DATA_DELAY)) \
                       $(if $(MEM_WRITE_ACK_DELAY),+mem-write-ack-delay=$(MEM_WRITE_ACK_DELAY)) \
                       $(if $(filter 1,$(TRACE)), +trace -t $(TRACE_FILE)) \
                       $(if $(filter 1,$(COV)),-c $(COV_FILE))

TB_TOP              := hpdcache_tb
DUT                 := hpdcache_wrapper

export SC_COPYRIGHT_MESSAGE=DISABLE

.PHONY: all
all: help

.PHONY: verilate build run run_no_check run_clobber
verilate: $(VERILATE_LOG)
$(VERILATE_LOG): print_config
build: $(VERILATE_LOG) $(BUILD_LOG)
run: $(BUILD_LOG) $(RUN_LOG) check
run_no_check: $(BUILD_LOG) $(RUN_LOG)
run_clobber: clean $(VERILATE_LOG) $(BUILD_LOG) $(RUN_LOG) check

.NOTPARALLEL: run run_no_check build run_clobber

define help_message
help: make [target] [arguments]

This is a Verilator (with SystemC) testbench for the HPDcache block.

It is a standalone testbench where the HPDcache is not connected to a processor
core. Requests are generated by agents using a sequence defined by the user.
Some sequences are already provided in the sequence_lib subdirectory.

The testbench also implements a memory response model that acts as the main
memory of the system.

All the requests and responses to/from the HPDcache are validated automatically
by the testbench scoreboard.

targets:

verilate                     Convert RTL into C++/SystemC sources

build <options>              Compile DUT and testbench sources

    -j<jobs>

run <options>                Execute the specified test sequence on the
                             testbench

    [SEQUENCE=$(SEQUENCE)] - test sequence
    [TRACE_SEQ_FILE=<path_to_file>] - execution trace file. Use it with SEQUENCE=from_trace
    [TRACE=$(TRACE)] - generate waveform (on VCD format)
    [TIMEOUT=$(TIMEOUT)] - maximum nb of run cycles
    [LOG_LEVEL=$(LOG_LEVEL)] - level of log verbosity (low = 0, 1, 2, high = 3)
    [NTRANSACTIONS=$(NTRANSACTIONS)] - nb of transactions during the test
    [SEED=$(SEED)] - random seed
    [ERROR_LIMIT=$(ERROR_LIMIT)] - limit of errors during simulation to stop
    [MEM_DELAY_PROFILE=weighted-range|fixed] - memory delay profile
    [MEM_READ_ADDRESS_DELAY=$(MEM_READ_ADDRESS_DELAY)] - fixed read address delay
    [MEM_READ_DATA_DELAY=$(MEM_READ_DATA_DELAY)] - fixed read data delay
    [MEM_WRITE_ADDRESS_DELAY=$(MEM_WRITE_ADDRESS_DELAY)] - fixed write address delay
    [MEM_WRITE_DATA_DELAY=$(MEM_WRITE_DATA_DELAY)] - fixed write data delay
    [MEM_WRITE_ACK_DELAY=$(MEM_WRITE_ACK_DELAY)] - fixed write acknowledgement delay

nonregression <options>      Execute a a non-regression test suite.
                             This suite executes the specified sequence
                             NTESTS nb of times. Each time a
                             different random seed is used

    [SEQUENCE=$(SEQUENCE)]
    [TIMEOUT=$(TIMEOUT)]
    [LOG_LEVEL=$(LOG_LEVEL)]
    [NTRANSACTIONS=$(NTRANSACTIONS)]
    [NTESTS=$(NTESTS)] - nb of times the sequence is executed
endef

SVLOG_SOURCES=\
$(subst $${HPDCACHE_DIR},$(HPDCACHE_DIR),\
$(shell sed -n -e '/.*\.sv/p' \
    $(HPDCACHE_DIR)/rtl/hpdcache.Flist hpdcache.vlt.Flist))

TB_CPP_HEADERS := $(shell find $(TB_DIR)/include $(TB_DIR)/sc_verif_lib \
    $(TB_DIR)/qemu_plugin $(TB_DIR)/sequence_lib -type f \
    \( -name '*.h' -o -name '*.hpp' \))

export help_message

.PHONY: help
help:
	$(Q)$(ECHO) "$${help_message}"

.PHONY: $(RUN_LOG)
$(RUN_LOG):
	$(Q)$(ECHO) "Running simulation... (LOG: $@)"
	$(Q)$(MKDIR) $(dir $@)
	$(Q)$(RM) $(TRACE_FILE)
	$(Q)$(BUILD_DIR)/V$(DUT) $(VERILATOR_RUNFLAGS) >& $@

.PHONY: check
check: $(RUN_LOG)
	$(Q)$(ECHO) "Checking log... (LOG: $<)"
	$(Q)$(SCANLOG) -pat scripts/scan_patterns/run_patterns.pat \
	    -att scripts/scan_patterns/run_attributes.pat \
	    -nowarn $< 2>&1 | tee $<.scan ; exit $${PIPESTATUS[0]}

.PHONY: debug
debug: build
	$(Q)$(MKDIR) $(LOG_DIR)
	$(Q)$(RM) $(TRACE_FILE)
	$(Q)$(GDB) $(BUILD_DIR)/V$(DUT) -ex "b sc_main" -ex "run $(VERILATOR_RUNFLAGS)"

.PHONY: nonreg
nonreg: nonregression

.PHONY: nonregression
nonregression:
	$(Q)$(ECHO) "Running non-regression testsuite with SEQUENCE=$(SEQUENCE)..."
	./scripts/run_nonregression.sh \
	    -s ${SEQUENCE} \
	    -n ${NTESTS} \
	    -t ${NTRANSACTIONS} \
	    -l ${LOG_DIR}/nonreg_${CONFIG_NAME}_${DATE_TIME} \
	    -c ${CONFIG} \
	    -d ${LOG_LEVEL} \
	    -f \
	    $(if $(filter 1,$(COV)),-e $(COV))

.PHONY: cov
cov: $(COV_MERGEFILE) $(COV_MERGEFILE).info
	$(Q)$(ECHO) "make: compile coverage data"
	$(Q)$(MKDIR) $(COV_DIR)
	$(Q)$(VERILATOR_COV) --annotate-points --annotate $(COV_DIR)/result $<

$(COV_MERGEFILE): $(filter-out $(COV_MERGEFILE), $(wildcard $(COV_DIR)/*.dat))
	$(Q)$(MKDIR) $(COV_DIR)
	$(Q)$(ECHO) "Merging coverage data into the $@ file"
	$(Q)$(VERILATOR_COV) --annotate-points --write $@ $^

$(COV_MERGEFILE).info: $(filter-out $(COV_MERGEFILE), $(wildcard $(COV_DIR)/*.dat))
	$(Q)$(MKDIR) $(COV_DIR)
	$(Q)$(ECHO) "Merging coverage data into the $@ file"
	$(Q)$(VERILATOR_COV) --annotate-points --write-info $@ $^

.PHONY: cov_html
cov_html: cov $(COV_HTML_DIR)/index.html

$(COV_HTML_DIR)/index.html: $(COV_MERGEFILE).info
	genhtml --branch-coverage --function-coverage -o coverage_html $<

$(VERILATE_LOG): $(SVLOG_SOURCES) $(BUILD_DIR)/miniz.o ${TB_DIR}/$(TB_TOP).cpp
	$(Q)$(ECHO) "Verilating the RTL sources... (LOG: $@)"
	$(Q)$(MKDIR) $(dir $@)
	$(Q)$(VERILATOR) --sc $(VERILATOR_FLAGS) -Mdir $(BUILD_DIR) \
	        $(if $(filter $(DISABLE_WAIVERS),1),,scripts/verilate_waivers.vlt) \
	        +incdir+$(HPDCACHE_DIR)/rtl/include \
	        +incdir+$(HPDCACHE_DIR)/rtl/src/utils/ecc \
	        $(SVLOG_SOURCES) \
	        --exe ${TB_DIR}/$(TB_TOP).cpp --top-module $(DUT) $(abspath $(BUILD_DIR)/miniz.o) >& $@
	$(Q)$(ECHO) "VERILATE FINISHED" >> $@
	$(Q)$(SCANLOG) -pat scripts/scan_patterns/verilate_patterns.pat \
	        -nowarn $@ |& tee $@.scan ; exit $${PIPESTATUS[0]}

$(BUILD_LOG): ${TB_DIR}/$(TB_TOP).cpp $(TB_CPP_HEADERS)
	$(Q)$(ECHO) "Building the testbench... (LOG: $@)"
	$(Q)$(MKDIR) $(dir $@)
	$(Q)$(MAKE) -s -C $(BUILD_DIR) -f "V$(DUT).mk" "V$(DUT)" $(VERILATOR_MAKEFLAGS) >& $@
	$(Q)$(ECHO) "BUILD FINISHED" >> $@
	$(Q)$(SCANLOG) -pat scripts/scan_patterns/build_patterns.pat \
	        -nowarn $@ |& tee $@.scan ; exit $${PIPESTATUS[0]}

$(BUILD_DIR)/miniz.o: $(MINIZ_DIR)/miniz.c $(MINIZ_DIR)/miniz.h
	$(Q)$(MKDIR) $(dir $@)
	$(Q)$(CC) -I$(MINIZ_DIR) -c -g -o $@ $<

.PHONY: clean clean_log clean_cover clean_all distclean
clean:
	$(Q)$(ECHO) "Cleaning build directory..."
	$(Q)$(RM) -r $(BUILD_DIR)

clean_log:
	$(Q)$(ECHO) "Cleaning logs directory..."
	$(Q)$(RM) -r $(LOG_DIR)

clean_cover:
	$(Q)$(ECHO) "Cleaning coverage directory..."
	$(Q)$(RM) -r $(COV_DIR) $(COV_HTML_DIR)

clean_all: clean clean_log clean_cover
distclean: clean_all

print_config:
	@printf "CONF_HPDCACHE_PA_WIDTH=$(CONF_HPDCACHE_PA_WIDTH)\n"
	@printf "CONF_HPDCACHE_SETS=$(CONF_HPDCACHE_SETS)\n"
	@printf "CONF_HPDCACHE_WAYS=$(CONF_HPDCACHE_WAYS)\n"
	@printf "CONF_HPDCACHE_WORD_WIDTH=$(CONF_HPDCACHE_WORD_WIDTH)\n"
	@printf "CONF_HPDCACHE_CL_WORDS=$(CONF_HPDCACHE_CL_WORDS)\n"
	@printf "CONF_HPDCACHE_REQ_WORDS=$(CONF_HPDCACHE_REQ_WORDS)\n"
	@printf "CONF_HPDCACHE_REQ_TRANS_ID_WIDTH=$(CONF_HPDCACHE_REQ_TRANS_ID_WIDTH)\n"
	@printf "CONF_HPDCACHE_REQ_SRC_ID_WIDTH=$(CONF_HPDCACHE_REQ_SRC_ID_WIDTH)\n"
	@printf "CONF_HPDCACHE_VICTIM_SEL=$(CONF_HPDCACHE_VICTIM_SEL)\n"
	@printf "CONF_HPDCACHE_DATA_WAYS_PER_RAM_WORD=$(CONF_HPDCACHE_DATA_WAYS_PER_RAM_WORD)\n"
	@printf "CONF_HPDCACHE_DATA_SETS_PER_RAM=$(CONF_HPDCACHE_DATA_SETS_PER_RAM)\n"
	@printf "CONF_HPDCACHE_ACCESS_WORDS=$(CONF_HPDCACHE_ACCESS_WORDS)\n"
	@printf "CONF_HPDCACHE_WBUF_DIR_ENTRIES=$(CONF_HPDCACHE_WBUF_DIR_ENTRIES)\n"
	@printf "CONF_HPDCACHE_WBUF_DATA_ENTRIES=$(CONF_HPDCACHE_WBUF_DATA_ENTRIES)\n"
	@printf "CONF_HPDCACHE_WBUF_WORDS=$(CONF_HPDCACHE_WBUF_WORDS)\n"
	@printf "CONF_HPDCACHE_WBUF_TIMECNT_WIDTH=$(CONF_HPDCACHE_WBUF_TIMECNT_WIDTH)\n"
	@printf "CONF_HPDCACHE_WBUF_SEND_FEEDTHROUGH=$(CONF_HPDCACHE_WBUF_SEND_FEEDTHROUGH)\n"
	@printf "CONF_HPDCACHE_MSHR_SETS=$(CONF_HPDCACHE_MSHR_SETS)\n"
	@printf "CONF_HPDCACHE_MSHR_WAYS=$(CONF_HPDCACHE_MSHR_WAYS)\n"
	@printf "CONF_HPDCACHE_MSHR_WAYS_PER_RAM_WORD=$(CONF_HPDCACHE_MSHR_WAYS_PER_RAM_WORD)\n"
	@printf "CONF_HPDCACHE_MSHR_SETS_PER_RAM=$(CONF_HPDCACHE_MSHR_SETS_PER_RAM)\n"
	@printf "CONF_HPDCACHE_MSHR_RAM_WBYTEENABLE=$(CONF_HPDCACHE_MSHR_RAM_WBYTEENABLE)\n"
	@printf "CONF_HPDCACHE_MSHR_USE_REGBANK=$(CONF_HPDCACHE_MSHR_USE_REGBANK)\n"
	@printf "CONF_HPDCACHE_CBUF_ENTRIES=$(CONF_HPDCACHE_CBUF_ENTRIES)\n"
	@printf "CONF_HPDCACHE_REFILL_FIFO_DEPTH=$(CONF_HPDCACHE_REFILL_FIFO_DEPTH)\n"
	@printf "CONF_HPDCACHE_REFILL_CORE_RSP_FEEDTHROUGH=$(CONF_HPDCACHE_REFILL_CORE_RSP_FEEDTHROUGH)\n"
	@printf "CONF_HPDCACHE_RTAB_ENTRIES=$(CONF_HPDCACHE_RTAB_ENTRIES)\n"
	@printf "CONF_HPDCACHE_FLUSH_ENTRIES=$(CONF_HPDCACHE_FLUSH_ENTRIES)\n"
	@printf "CONF_HPDCACHE_FLUSH_FIFO_DEPTH=$(CONF_HPDCACHE_FLUSH_FIFO_DEPTH)\n"
	@printf "CONF_HPDCACHE_MEM_ADDR_WIDTH=$(CONF_HPDCACHE_MEM_ADDR_WIDTH)\n"
	@printf "CONF_HPDCACHE_MEM_ID_WIDTH=$(CONF_HPDCACHE_MEM_ID_WIDTH)\n"
	@printf "CONF_HPDCACHE_MEM_DATA_WIDTH=$(CONF_HPDCACHE_MEM_DATA_WIDTH)\n"
	@printf "CONF_HPDCACHE_WT_ENABLE=$(CONF_HPDCACHE_WT_ENABLE)\n"
	@printf "CONF_HPDCACHE_WB_ENABLE=$(CONF_HPDCACHE_WB_ENABLE)\n"
	@printf "CONF_HPDCACHE_LOW_LATENCY=$(CONF_HPDCACHE_LOW_LATENCY)\n"
	@printf "CONF_HPDCACHE_ECC_ENABLE=$(CONF_HPDCACHE_ECC_ENABLE)\n"
	@printf "CONF_HPDCACHE_ECC_SCRUBBER_ENABLE=$(CONF_HPDCACHE_ECC_SCRUBBER_ENABLE)\n"
