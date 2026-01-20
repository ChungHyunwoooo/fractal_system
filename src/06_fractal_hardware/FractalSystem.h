#ifndef FRACTAL_SYSTEM_H
#define FRACTAL_SYSTEM_H

#include "FractalProcessor.h"
#include "MyBrot.h"
#include "MyDMAC.h"
#include "SimpleLCD.h"
#include "SimpleMemory.h"
#include "AXI_bus.h"

SC_MODULE(SYSTEM) {

    AXI_SIGNALS slave_wire_[6];

    AXI_SIGNALS master_wire_[2];

    sc_clock clk_;


    sc_signal <bool> brot_interrupt_;

    sc_signal <bool> dmac_interrupt_;


    fractal_processor* processor_;


    simple_LCD* my_lcd_;

    simple_memory* memory_;


    MyDMAC* dmac_;

    AXI_BUS* bus_;

    Mybrot *mybrot_;

    SC_CTOR(SYSTEM) : clk_("clk", 10, SC_NS) {

        processor_ = new fractal_processor("processor", 1);

        my_lcd_ = new simple_LCD("myLCD", FRAME_BUFF_BASE, SCRN_WIDTH, SCRN_HEIGHT);

        memory_ = new simple_memory("memory", RESULT_BUFF_BASE, RESULT_BUFF_SIZE);

        dmac_ = new MyDMAC("DMAC", 2, DMAC_BASE);

        bus_ = new AXI_BUS("Bus", 2, 4);

        mybrot_ = new Mybrot("Brot", BROT_BASE, BROT_SIZE);


        bus_->clk(clk_);

        processor_->master_interface_->clk(clk_);

        processor_->brot_interrupt(brot_interrupt_);

        processor_->dmac_interrupt(dmac_interrupt_);

        memory_->slave_interface_->clk(clk_);

        my_lcd_->slave_interface_->clk(clk_);

        dmac_->slave_interface_->clk(clk_);

        dmac_->master_interface_->clk(clk_);

        dmac_->interrupt(dmac_interrupt_);

        mybrot_->slave_interface_->clk(clk_);

        mybrot_->interrupt(brot_interrupt_);


        bind_port_signal(&(dmac_->master_interface_->ports), master_wire_[1]);



        bind_port_signal(&(processor_->master_interface_->ports), master_wire_[0]);



        bind_port_signal(&(bus_->mPorts[0]), master_wire_[0]);

        bind_port_signal(&(bus_->mPorts[1]), master_wire_[1]);


        bind_port_signal(&(my_lcd_->slave_interface_->ports), slave_wire_[0]);

        bind_port_signal(&(memory_->slave_interface_->ports), slave_wire_[1]);

        bind_port_signal(&(dmac_->slave_interface_->ports), slave_wire_[2]);

        bind_port_signal(&(mybrot_->slave_interface_->ports), slave_wire_[3]);



        bind_port_signal(&(bus_->sPorts[0]), slave_wire_[0]);

        bind_port_signal(&(bus_->sPorts[1]), slave_wire_[1]);

        bind_port_signal(&(bus_->sPorts[2]), slave_wire_[2]);

        bind_port_signal(&(bus_->sPorts[3]), slave_wire_[3]);

    }


    

};

#endif // FRACTAL_SYSTEM_H
