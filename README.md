# Fractal Rendering with SystemC

Progressive learning project for Mandelbrot set rendering - from pure software to hardware-accelerated SystemC models.

## Project Structure

```
src/
├── common/                 # Shared AXI protocol modules
├── 01_software/            # Pure C++ implementation
├── 02_axi_simple/          # AXI simple protocol
├── 03_axi_bus/             # AXI bus with arbitration
├── 04_fractal_cpu/         # CPU-only fractal system
├── 05_fractal_dmac/        # Fractal with DMAC
└── 06_fractal_hardware/    # Full hardware acceleration
```

## Quick Start

### Requirements
- C++17 compiler (g++ 7.0+)
- SystemC 2.3.4 (included as submodule, built automatically)

### Clone and Build
```bash
# Clone with submodules
git clone --recursive https://github.com/yourusername/fractal_system.git
cd fractal_system

# Build all (SystemC will be built automatically on first run)
make all              # Build lectures 01-06
```

If you already cloned without `--recursive`:
```bash
git submodule update --init --recursive
make all
```

### Build & Run Individual Lectures
```bash
make lecture01 && ./bin/lecture01    # Software only
make lecture02 && ./bin/lecture02    # AXI simple protocol
make lecture03 && ./bin/lecture03    # AXI bus with arbitration
make lecture04 && ./bin/lecture04    # CPU-only fractal (generates BMP)
make lecture05 && ./bin/lecture05    # CPU + DMAC (generates BMP)
make lecture06 && ./bin/lecture06    # Full HW acceleration (generates BMP)
```

### Clean
```bash
make clean            # Remove build/, bin/, *.bmp
```

## Lectures Overview

### Lecture 01: Pure Software
**File**: `01_software/fractal.cpp`
**Output**: Console progress (no BMP)
**Components**: Pure C++ Mandelbrot calculation

Simple software implementation using fixed-point arithmetic.
No SystemC, no hardware components.

```bash
make lecture01
./bin/lecture01
```

---

### Lecture 02: AXI Simple Protocol
**Files**: `02_axi_simple/`
**Output**: SystemC simulation
**Components**:
- SimpleMaster: AXI master
- SimpleSlave: AXI slave (memory)
- AXI protocol handshaking

Basic AXI read/write transactions between master and slave.
Learn AXI protocol fundamentals.

```bash
make lecture02
./bin/lecture02
```

---

### Lecture 03: AXI Bus with Arbitration
**Files**: `03_axi_bus/`
**Output**: SystemC simulation
**Components**:
- Multiple masters
- Multiple slaves
- AXI_BUS with arbitration

Multi-master system with bus arbitration.
Learn system interconnect design.

```bash
make lecture03
./bin/lecture03
```

---

### Lecture 04: CPU-Only Fractal System
**Files**: `04_fractal_cpu/`
**Output**: BMP file (320x200)
**Components**:
- FractalProcessor (CPU software calculation)
- SimpleLCD (framebuffer → BMP)
- SimpleMemory (result buffer)
- AXI Bus (1 master, 2 slaves)

**Key Point**: CPU calculates Mandelbrot in software.
No hardware accelerators. LCD generates BMP when frame complete.

**Defines**: `-DBROT_SOFTWARE -DCOMPILE_CPU_COPY`

```bash
make lecture04
./bin/lecture04
# Check for *.bmp files
```

---

### Lecture 05: Fractal with DMAC
**Files**: `05_fractal_dmac/`
**Output**: BMP file
**Components**:
- FractalProcessor (CPU)
- MyDMAC (DMA controller)
- SimpleLCD
- SimpleMemory
- AXI Bus (2 masters, 3 slaves)

**Key Point**: Adds DMAC for efficient memory-to-memory transfers.
CPU calculates, DMAC moves data. Reduces CPU overhead.

**Defines**: `-DBROT_SOFTWARE -DCOMPILE_DMAC_INTERRUPT`

```bash
make lecture05
./bin/lecture05
```

---

### Lecture 06: Full Hardware Acceleration
**Files**: `06_fractal_hardware/`
**Output**: BMP file
**Components**:
- FractalProcessor (CPU coordinator)
- MyBrot (Mandelbrot hardware accelerator)
- MyDMAC (DMA controller)
- SimpleLCD
- SimpleMemory
- AXI Bus (2 masters, 4 slaves)

**Key Point**: Brot hardware calculates Mandelbrot much faster.
CPU offloads computation to dedicated hardware.

**Defines**: `-DBROT_HARDWARE_INTERRUPT -DCOMPILE_DMAC_INTERRUPT`

```bash
make lecture06
./bin/lecture06
```

---

## Performance Comparison

Cycle counts and speedup for 320x200 Mandelbrot rendering (clock: 10ns period):

| Lecture | Configuration | Total Cycles | Time (ns) | Time (ms) | Speedup | Cache Hit Rate |
|---------|--------------|--------------|-----------|-----------|---------|----------------|
| 04 | CPU-only | 62,205,366 | 622,053,660 | 622.05 | 1.0x | 95.0% |
| 05 | CPU + DMAC | 52,806,980 | 528,069,800 | 528.07 | **1.18x** | 95.0% |
| 06 | HW Accelerated | 5,568,707 | 55,687,070 | 55.69 | **11.17x** | 95.0% |

**Key Findings**:
- **Hardware acceleration**: Brot provides **11.17x speedup** (622ms → 56ms)
- **DMAC benefits**: Interrupt-driven DMA provides **1.18x speedup** (622ms → 528ms), freeing CPU during data transfers
- **Cache efficiency**: 95% hit rate across all configurations

**Detailed Metrics**:

| Metric | L04 (CPU) | L05 (DMAC) | L06 (Brot) |
|--------|-----------|------------|------------|
| Execution Time | 622.05 ms | 528.07 ms | 55.69 ms |
| Cache Hits | 7,612,949 | 6,426,969 | 578,815 |
| Cache Misses | 400,682 | 338,262 | 30,464 |
| Hit Rate | 95.0% | 95.0% | 95.0% |
| Copy Other Jobs | - | 0 | 0 |
| Brot Other Jobs | - | - | 0 |

## Key Differences Between Lectures

| Feature | 01 | 02 | 03 | 04 | 05 | 06 |
|---------|----|----|----|----|----|----|
| Software Fractal | ✓ | - | - | ✓ | ✓ | - |
| Hardware Fractal | - | - | - | - | - | ✓ |
| SystemC | - | ✓ | ✓ | ✓ | ✓ | ✓ |
| AXI Protocol | - | ✓ | ✓ | ✓ | ✓ | ✓ |
| Bus Arbitration | - | - | ✓ | ✓ | ✓ | ✓ |
| LCD Output | - | - | - | ✓ | ✓ | ✓ |
| DMAC | - | - | - | - | ✓ | ✓ |
| Brot HW Accelerator | - | - | - | - | - | ✓ |

## Output Files

### BMP Generation
- **Trigger**: LCD framebuffer receives full frame (320x200 pixels)
- **Filename**: `<timestamp>_simple_LCD.bmp` or `<timestamp>_memory.bmp`
- **Format**: 24-bit BMP (320x200, 64KB)

### When BMP is Created
Lectures 04-06 generate BMP files when:
1. Fractal calculation completes
2. Data written to LCD framebuffer
3. Full frame received (320x200 = 64000 bytes)
4. `PrintfFrameBuffer()` automatically called

## How the CPU Works

FractalProcessor simulates a real ARM CPU with cycle-accurate timing:

1. **ARM Assembly Analysis**: Compile C code to ARM, analyze instructions
2. **Instruction Counting**: Count store, load, jump, mul, div, else operations
3. **Cycle Calculation**: Each instruction type has different latency
4. **Cache Simulation**: 95% hit rate, 100 cycles miss penalty
5. **Interrupt Controller**: CPU can do other work while HW is busy

**Example**:
```cpp
/*
    8c: b580        push    {r7, lr}
    8e: b08e        sub sp, #56
    ...
    total 24, store 10, load 4, else 7
*/
SoftwareDelay(10, 4, 0, 0, 0, 7);  // Simulates 24 ARM instructions
```

This is why hardware acceleration gives **37x speedup**!

## Troubleshooting

### No BMP files generated
**Cause**: Conditional compilation disabled or simulation stopped early
**Solution**:
- Check `FRACTAL_LOOP` in FractalProcessor.h (default: 1)
- Ensure simulation completes full frame
- Look for BMP files in current directory

### SystemC not found or build fails
**Cause**: Submodule not initialized or build error

**Solution**:
```bash
# Initialize submodule if not done already
git submodule update --init --recursive

# Clean and rebuild SystemC
rm -rf external/systemc external/systemc-src/build
make systemc

# Or set custom SystemC path (optional)
export SYSTEMC_HOME=/path/to/systemc
export LD_LIBRARY_PATH=$SYSTEMC_HOME/lib-linux64:$LD_LIBRARY_PATH
```

### Compilation warnings
All warnings have been fixed. Build should be clean.

## Code Style

- Google C++ Style Guide
- Member variables: `trailing_underscore_`
- Functions: `CamelCase`
- Variables: `snake_case`
- 4 spaces (no tabs)

## License

Copyright (C) 2007 ARM Limited. Educational use only.
