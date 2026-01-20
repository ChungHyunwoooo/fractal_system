#ifndef SIMPLE_SYSTEM_03_H
#define SIMPLE_SYSTEM_03_H

#include "SimpleMaster.h"
#include "SimpleSlave.h"
#include "AXI_bus.h"

/**
 * Simple System Module (Multi-Master)
 *
 * Top-level module with two masters, one slave, and AXI bus arbiter.
 *
 * Architecture:
 *   Master1 ---+
 *              |
 *   Master2 ---+--> AXI Bus ----> Slave (Memory)
 */
SC_MODULE(Simple_system) {
    simple_master* master1_;
    simple_master* master2_;
    simple_slave* slave_;
    AXI_BUS* bus_;

    AXI_SIGNALS slave_wire_[1];
    AXI_SIGNALS master_wire_[2];

    sc_clock sys_clock_{"sys_clock", 10, SC_NS};

    SC_CTOR(Simple_system) {
        // Create modules
        master1_ = new simple_master("master1", 0);
        master2_ = new simple_master("master2", 1);
        slave_ = new simple_slave("slave", 0x0000, 1000);
        bus_ = new AXI_BUS("bus", 2, 1);

        // Connect clocks
        master1_->master_interface_->clk(sys_clock_);
        master2_->master_interface_->clk(sys_clock_);
        slave_->slave_interface_->clk(sys_clock_);
        bus_->clk(sys_clock_);

        // Bind master ports to wires
        bind_port_signal(&(master1_->master_interface_->ports), master_wire_[0]);
        bind_port_signal(&(master2_->master_interface_->ports), master_wire_[1]);

        // Bind slave ports to wires
        bind_port_signal(&(slave_->slave_interface_->ports), slave_wire_[0]);

        // Bind bus ports to wires
        bind_port_signal(&(bus_->mPorts[0]), master_wire_[0]);
        bind_port_signal(&(bus_->mPorts[1]), master_wire_[1]);
        bind_port_signal(&(bus_->sPorts[0]), slave_wire_[0]);
    }

    ~Simple_system() {
        delete master1_;
        delete master2_;
        delete slave_;
        delete bus_;
    }
};

#endif // SIMPLE_SYSTEM_03_H
