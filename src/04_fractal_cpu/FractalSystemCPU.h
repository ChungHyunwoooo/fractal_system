#ifndef FRACTAL_SYSTEM_CPU_H
#define FRACTAL_SYSTEM_CPU_H

#include "FractalProcessor.h"
#include "SimpleLCD.h"
#include "SimpleMemory.h"
#include "AXI_bus.h"

/**
 * Lecture 04: CPU-only Fractal System
 *
 * Components:
 * - FractalProcessor (CPU) - Software fractal calculation
 * - SimpleLCD - Display output (BMP file)
 * - SimpleMemory - Result buffer
 * - AXI Bus - Interconnect
 *
 * No hardware accelerators (no Brot, no DMAC)
 */
SC_MODULE(FRACTAL_SYSTEM_CPU) {
    AXI_SIGNALS slave_wire_[2];
    AXI_SIGNALS master_wire_[1];
    sc_clock clk_;
    sc_signal<bool> dummy_brot_interrupt_;
    sc_signal<bool> dummy_dmac_interrupt_;

    fractal_processor* processor_;
    simple_LCD* my_lcd_;
    simple_memory* memory_;
    AXI_BUS* bus_;

    SC_CTOR(FRACTAL_SYSTEM_CPU) : clk_("clk", 10, SC_NS) {
        processor_ = new fractal_processor("processor", 0);
        my_lcd_ = new simple_LCD("LCD", FRAME_BUFF_BASE, SCRN_WIDTH, SCRN_HEIGHT);
        memory_ = new simple_memory("memory", RESULT_BUFF_BASE, RESULT_BUFF_SIZE);
        bus_ = new AXI_BUS("Bus", 1, 2);

        // Connect clocks
        bus_->clk(clk_);
        processor_->master_interface_->clk(clk_);
        processor_->brot_interrupt(dummy_brot_interrupt_);
        processor_->dmac_interrupt(dummy_dmac_interrupt_);
        memory_->slave_interface_->clk(clk_);
        my_lcd_->slave_interface_->clk(clk_);

        // Bind master ports
        bind_port_signal(&(processor_->master_interface_->ports), master_wire_[0]);
        bind_port_signal(&(bus_->mPorts[0]), master_wire_[0]);

        // Bind slave ports
        bind_port_signal(&(my_lcd_->slave_interface_->ports), slave_wire_[0]);
        bind_port_signal(&(memory_->slave_interface_->ports), slave_wire_[1]);
        bind_port_signal(&(bus_->sPorts[0]), slave_wire_[0]);
        bind_port_signal(&(bus_->sPorts[1]), slave_wire_[1]);
    }
};

#endif // FRACTAL_SYSTEM_CPU_H
