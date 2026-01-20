#ifndef FRACTAL_SYSTEM_DMAC_H
#define FRACTAL_SYSTEM_DMAC_H

#include "FractalProcessor.h"
#include "MyDMAC.h"
#include "SimpleLCD.h"
#include "SimpleMemory.h"
#include "AXI_bus.h"

/**
 * Lecture 05: Fractal System with DMAC
 *
 * Components:
 * - FractalProcessor (CPU) - Software fractal calculation
 * - MyDMAC - DMA controller for memory transfers
 * - SimpleLCD - Display output (BMP file)
 * - SimpleMemory - Result buffer
 * - AXI Bus - Interconnect
 *
 * Hardware accelerator: DMAC only (no Brot)
 */
SC_MODULE(FRACTAL_SYSTEM_DMAC) {
    AXI_SIGNALS slave_wire_[3];
    AXI_SIGNALS master_wire_[2];
    sc_clock clk_;
    sc_signal<bool> dmac_interrupt_;
    sc_signal<bool> dummy_brot_interrupt_;

    fractal_processor* processor_;
    simple_LCD* my_lcd_;
    simple_memory* memory_;
    MyDMAC* dmac_;
    AXI_BUS* bus_;

    SC_CTOR(FRACTAL_SYSTEM_DMAC) : clk_("clk", 10, SC_NS) {
        processor_ = new fractal_processor("processor", 0);
        my_lcd_ = new simple_LCD("LCD", FRAME_BUFF_BASE, SCRN_WIDTH, SCRN_HEIGHT);
        memory_ = new simple_memory("memory", RESULT_BUFF_BASE, RESULT_BUFF_SIZE);
        dmac_ = new MyDMAC("DMAC", 1, DMAC_BASE);
        bus_ = new AXI_BUS("Bus", 2, 3);

        // Connect clocks
        bus_->clk(clk_);
        processor_->master_interface_->clk(clk_);
        processor_->brot_interrupt(dummy_brot_interrupt_);
        processor_->dmac_interrupt(dmac_interrupt_);
        memory_->slave_interface_->clk(clk_);
        my_lcd_->slave_interface_->clk(clk_);
        dmac_->slave_interface_->clk(clk_);
        dmac_->master_interface_->clk(clk_);
        dmac_->interrupt(dmac_interrupt_);

        // Bind master ports
        bind_port_signal(&(processor_->master_interface_->ports), master_wire_[0]);
        bind_port_signal(&(dmac_->master_interface_->ports), master_wire_[1]);
        bind_port_signal(&(bus_->mPorts[0]), master_wire_[0]);
        bind_port_signal(&(bus_->mPorts[1]), master_wire_[1]);

        // Bind slave ports
        bind_port_signal(&(my_lcd_->slave_interface_->ports), slave_wire_[0]);
        bind_port_signal(&(memory_->slave_interface_->ports), slave_wire_[1]);
        bind_port_signal(&(dmac_->slave_interface_->ports), slave_wire_[2]);
        bind_port_signal(&(bus_->sPorts[0]), slave_wire_[0]);
        bind_port_signal(&(bus_->sPorts[1]), slave_wire_[1]);
        bind_port_signal(&(bus_->sPorts[2]), slave_wire_[2]);
    }
};

#endif // FRACTAL_SYSTEM_DMAC_H
