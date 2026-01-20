#ifndef MEMORY_MAP_H
#define MEMORY_MAP_H

#include <iostream>
#include <systemc.h>

// Screen dimensions
constexpr int SCRN_WIDTH = 320;
constexpr int SCRN_HEIGHT = 200;

// Slave base addresses
constexpr uint32_t SLAVE_BASE_ADDR_00 = 0x00000000;
constexpr uint32_t SLAVE_BASE_ADDR_01 = 0x01000000;
constexpr uint32_t SLAVE_BASE_ADDR_02 = 0x02000000;
constexpr uint32_t SLAVE_BASE_ADDR_03 = 0x03000000;
constexpr uint32_t SLAVE_BASE_ADDR_04 = 0x40000000;
constexpr uint32_t SLAVE_BASE_ADDR_05 = 0x50000000;
constexpr uint32_t SLAVE_BASE_ADDR_06 = 0x60000000;
constexpr uint32_t SLAVE_BASE_ADDR_07 = 0x70000000;
constexpr uint32_t SLAVE_BASE_ADDR_08 = 0x80000000;
constexpr uint32_t SLAVE_BASE_ADDR_09 = 0x90000000;
constexpr uint32_t SLAVE_BASE_ADDR_10 = 0x10000000;
constexpr uint32_t SLAVE_BASE_ADDR_11 = 0x11000000;
constexpr uint32_t SLAVE_BASE_ADDR_12 = 0x12000000;
constexpr uint32_t SLAVE_BASE_ADDR_13 = 0x13000000;
constexpr uint32_t SLAVE_BASE_ADDR_14 = 0x14000000;
constexpr uint32_t SLAVE_BASE_ADDR_15 = 0x15000000;

// Slave address sizes
constexpr uint32_t SLAVE_ADDR_SIZE_00 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_01 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_02 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_03 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_04 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_05 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_06 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_07 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_08 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_09 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_10 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_11 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_12 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_13 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_14 = 0x01000000;
constexpr uint32_t SLAVE_ADDR_SIZE_15 = 0x01000000;

// DMA Controller offsets
constexpr uint32_t DMAC_OFF_STATE = 0x00;
constexpr uint32_t DMAC_OFF_INTERRUPT = 0x04;
constexpr uint32_t DMAC_OFF_INT_ENABLE = 0x08;
constexpr uint32_t DMAC_OFF_SRC_ADDR = 0x0C;
constexpr uint32_t DMAC_OFF_DST_ADDR = 0x10;
constexpr uint32_t DMAC_OFF_DATASIZE = 0x14;
constexpr uint32_t DMAC_OFF_OPSTART = 0x18;

// Data sizes
constexpr uint8_t DATA_SIZE_1BYTE = 0b000;
constexpr uint8_t DATA_SIZE_2BYTE = 0b001;
constexpr uint8_t DATA_SIZE_4BYTE = 0b010;

// Burst types
constexpr uint8_t BURST_FIXED = 0b00;
constexpr uint8_t BURST_INCR = 0b01;

// Burst lengths
constexpr uint8_t BURST_LEN_01 = 0x0;
constexpr uint8_t BURST_LEN_02 = 0x1;
constexpr uint8_t BURST_LEN_03 = 0x2;
constexpr uint8_t BURST_LEN_04 = 0x3;
constexpr uint8_t BURST_LEN_05 = 0x4;
constexpr uint8_t BURST_LEN_06 = 0x5;
constexpr uint8_t BURST_LEN_07 = 0x6;
constexpr uint8_t BURST_LEN_08 = 0x7;
constexpr uint8_t BURST_LEN_09 = 0x8;
constexpr uint8_t BURST_LEN_10 = 0x9;
constexpr uint8_t BURST_LEN_11 = 0xA;
constexpr uint8_t BURST_LEN_12 = 0xB;
constexpr uint8_t BURST_LEN_13 = 0xC;
constexpr uint8_t BURST_LEN_14 = 0xD;
constexpr uint8_t BURST_LEN_15 = 0xE;
constexpr uint8_t BURST_LEN_16 = 0xF;

// Memory-mapped peripheral base addresses
constexpr uint32_t FRAME_BUFF_BASE = SLAVE_BASE_ADDR_00;
constexpr uint32_t RESULT_BUFF_BASE = SLAVE_BASE_ADDR_01;
constexpr uint32_t RESULT_BUFF_SIZE = SLAVE_ADDR_SIZE_01;
constexpr uint32_t DMAC_BASE = SLAVE_BASE_ADDR_02;
constexpr uint32_t DMAC_SIZE = SLAVE_ADDR_SIZE_02;
constexpr uint32_t BROT_BASE = SLAVE_BASE_ADDR_03;
constexpr uint32_t BROT_SIZE = SLAVE_ADDR_SIZE_03;

// Brot (Mandelbrot accelerator) register offsets
constexpr uint32_t BROT_REG_OFFSET_STATE = 0x00;
constexpr uint32_t BROT_REG_OFFSET_INTERRUPT = 0x04;
constexpr uint32_t BROT_REG_OFFSET_INT_ENABLE = 0x08;
constexpr uint32_t BROT_REG_OFFSET_PX = 0x0C;
constexpr uint32_t BROT_REG_OFFSET_PY = 0x10;
constexpr uint32_t BROT_REG_OFFSET_DX = 0x14;
constexpr uint32_t BROT_REG_OFFSET_OPSTART = 0x18;
constexpr uint32_t BROT_REG_OFFSET_COL00 = 0x1C;
constexpr uint32_t BROT_REG_OFFSET_COL15 = 0x58;

#endif // MEMORY_MAP_H
