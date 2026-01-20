# Fractal Rendering Project Makefile

# Directories
SRC_DIR := src
BUILD_DIR := build
BIN_DIR := bin
EXTERNAL_DIR := external

# Compiler settings
CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra
OPTFLAGS := -O2

# SystemC settings
SYSTEMC_SRC := $(EXTERNAL_DIR)/systemc-src
SYSTEMC_PATH := $(EXTERNAL_DIR)/systemc
ifeq ($(wildcard $(SYSTEMC_PATH)/include/systemc.h),)
    ifdef SYSTEMC_HOME
        SYSTEMC_PATH := $(SYSTEMC_HOME)
    endif
endif

# Detect lib directory (lib, lib64, or lib-linux64)
ifneq ($(wildcard $(SYSTEMC_PATH)/lib-linux64),)
    SYSTEMC_LIB := $(SYSTEMC_PATH)/lib-linux64
else ifneq ($(wildcard $(SYSTEMC_PATH)/lib64),)
    SYSTEMC_LIB := $(SYSTEMC_PATH)/lib64
else
    SYSTEMC_LIB := $(SYSTEMC_PATH)/lib
endif

SYSTEMC_INCLUDE := -I$(SYSTEMC_PATH)/include
SYSTEMC_LIBDIR := -L$(SYSTEMC_LIB)
SYSTEMC_LIBS := -lsystemc
SYSTEMC_RPATH := -Wl,-rpath,$(SYSTEMC_LIB)

# Build SystemC from submodule if needed
.PHONY: systemc
systemc:
	@if [ ! -f "$(SYSTEMC_PATH)/include/systemc.h" ]; then \
		echo "Building SystemC 2.3.4 from submodule..."; \
		if [ ! -d "$(SYSTEMC_SRC)" ]; then \
			echo "Error: SystemC submodule not found. Run: git submodule update --init --recursive"; \
			exit 1; \
		fi; \
		mkdir -p $(SYSTEMC_SRC)/build; \
		INSTALL_DIR=$$(cd . && pwd)/$(SYSTEMC_PATH); \
		cd $(SYSTEMC_SRC)/build && \
		cmake .. -DCMAKE_CXX_STANDARD=17 \
			-DCMAKE_INSTALL_PREFIX="$$INSTALL_DIR" \
			-DCMAKE_BUILD_TYPE=Release \
			-DBUILD_SHARED_LIBS=OFF && \
		$(MAKE) -j$$(nproc) && \
		$(MAKE) install && \
		echo "SystemC built and installed to $(SYSTEMC_PATH)"; \
	else \
		echo "SystemC already built at $(SYSTEMC_PATH)"; \
	fi

.PHONY: all clean help dirs systemc \
        lecture01 lecture02 lecture03 lecture04 lecture05 lecture06 \
        run-lecture01 run-lecture02 run-lecture03 run-lecture04 run-lecture05 run-lecture06

all: dirs lecture01 lecture02 lecture03 lecture04 lecture05 lecture06

dirs:
	@mkdir -p $(BUILD_DIR)/01_software
	@mkdir -p $(BUILD_DIR)/02_axi_simple
	@mkdir -p $(BUILD_DIR)/03_axi_bus
	@mkdir -p $(BUILD_DIR)/04_fractal_cpu
	@mkdir -p $(BUILD_DIR)/05_fractal_dmac
	@mkdir -p $(BUILD_DIR)/06_fractal_hardware
	@mkdir -p $(BIN_DIR)

# Lecture 01: Pure software fractal
lecture01: dirs
	@echo "Building Lecture 01 (Software)..."
	$(CXX) $(CXXFLAGS) $(OPTFLAGS) \
		$(SRC_DIR)/01_software/fractal.cpp \
		-o $(BIN_DIR)/lecture01

# Lecture 02: AXI simple protocol
lecture02: dirs systemc
	@echo "Building Lecture 02 (AXI Simple)..."
	$(CXX) $(CXXFLAGS) $(SYSTEMC_INCLUDE) -I$(SRC_DIR)/common \
		-c $(SRC_DIR)/02_axi_simple/main.cpp \
		-o $(BUILD_DIR)/02_axi_simple/main.o
	$(CXX) $(BUILD_DIR)/02_axi_simple/main.o \
		$(SYSTEMC_LIBDIR) $(SYSTEMC_LIBS) $(SYSTEMC_RPATH) \
		-o $(BIN_DIR)/lecture02

# Lecture 03: AXI bus with arbitration
lecture03: dirs systemc
	@echo "Building Lecture 03 (AXI Bus)..."
	$(CXX) $(CXXFLAGS) $(SYSTEMC_INCLUDE) -I$(SRC_DIR)/common \
		-c $(SRC_DIR)/03_axi_bus/main.cpp \
		-o $(BUILD_DIR)/03_axi_bus/main.o
	$(CXX) $(BUILD_DIR)/03_axi_bus/main.o \
		$(SYSTEMC_LIBDIR) $(SYSTEMC_LIBS) $(SYSTEMC_RPATH) \
		-o $(BIN_DIR)/lecture03

# Lecture 04: CPU-only fractal system
lecture04: dirs systemc
	@echo "Building Lecture 04 (Fractal CPU)..."
	$(CXX) $(CXXFLAGS) -DBROT_SOFTWARE -DCOMPILE_CPU_COPY $(SYSTEMC_INCLUDE) -I$(SRC_DIR)/common \
		-c $(SRC_DIR)/04_fractal_cpu/main.cpp \
		-o $(BUILD_DIR)/04_fractal_cpu/main.o
	$(CXX) $(BUILD_DIR)/04_fractal_cpu/main.o \
		$(SYSTEMC_LIBDIR) $(SYSTEMC_LIBS) $(SYSTEMC_RPATH) \
		-o $(BIN_DIR)/lecture04

# Lecture 05: Fractal with DMAC
lecture05: dirs systemc
	@echo "Building Lecture 05 (Fractal + DMAC)..."
	$(CXX) $(CXXFLAGS) -DBROT_SOFTWARE -DCOMPILE_DMAC_INTERRUPT $(SYSTEMC_INCLUDE) -I$(SRC_DIR)/common \
		-c $(SRC_DIR)/05_fractal_dmac/main.cpp \
		-o $(BUILD_DIR)/05_fractal_dmac/main.o
	$(CXX) $(BUILD_DIR)/05_fractal_dmac/main.o \
		$(SYSTEMC_LIBDIR) $(SYSTEMC_LIBS) $(SYSTEMC_RPATH) \
		-o $(BIN_DIR)/lecture05

# Lecture 06: Full hardware accelerated
lecture06: dirs systemc
	@echo "Building Lecture 06 (Hardware Accel)..."
	$(CXX) $(CXXFLAGS) -DBROT_HARDWARE_INTERRUPT -DCOMPILE_DMAC_INTERRUPT $(SYSTEMC_INCLUDE) -I$(SRC_DIR)/common \
		-c $(SRC_DIR)/06_fractal_hardware/main.cpp \
		-o $(BUILD_DIR)/06_fractal_hardware/main.o
	$(CXX) $(BUILD_DIR)/06_fractal_hardware/main.o \
		$(SYSTEMC_LIBDIR) $(SYSTEMC_LIBS) $(SYSTEMC_RPATH) \
		-o $(BIN_DIR)/lecture06

# Run targets
run-lecture01: lecture01
	@./$(BIN_DIR)/lecture01

run-lecture02: lecture02
	@./$(BIN_DIR)/lecture02

run-lecture03: lecture03
	@./$(BIN_DIR)/lecture03

run-lecture04: lecture04
	@./$(BIN_DIR)/lecture04

run-lecture05: lecture05
	@./$(BIN_DIR)/lecture05

run-lecture06: lecture06
	@./$(BIN_DIR)/lecture06

clean:
	@echo "Cleaning..."
	@rm -rf $(BUILD_DIR) $(BIN_DIR) *.bmp

help:
	@echo "Fractal Rendering Project"
	@echo ""
	@echo "Lectures:"
	@echo "  01 - Pure software fractal"
	@echo "  02 - AXI simple protocol"
	@echo "  03 - AXI bus with arbitration"
	@echo "  04 - CPU-only fractal system"
	@echo "  05 - Fractal with DMAC"
	@echo "  06 - Full hardware accelerated"
	@echo ""
	@echo "Usage:"
	@echo "  make all              - Build all lectures"
	@echo "  make lecture01        - Build lecture 1"
	@echo "  make lecture02        - Build lecture 2"
	@echo "  make lecture03        - Build lecture 3"
	@echo "  make lecture04        - Build lecture 4"
	@echo "  make lecture05        - Build lecture 5"
	@echo "  make lecture06        - Build lecture 6"
	@echo "  make run-lecture01    - Run lecture 1"
	@echo "  make clean            - Remove all build artifacts"
	@echo ""
	@echo "SystemC: Automatically built from submodule on first 'make'"
