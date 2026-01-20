#ifndef SIMPLE_SYSTEM_H
#define SIMPLE_SYSTEM_H

#include "SimpleMaster.h"
#include "SimpleSlave.h"

/**
 * Simple System Module
 *
 * Top-level module connecting master and slave via AXI signals.
 *
 * Architecture:
 *   Master <--> AXI Signals <--> Slave
 */
SC_MODULE(Simple_system) {
    simple_master* master_;
    simple_slave* slave_;

    sc_clock sys_clock_{"sys_clock", 10, SC_NS};
    AXI_SIGNALS wire_;

    SC_CTOR(Simple_system) {
        // Create modules
        master_ = new simple_master("master");
        slave_ = new simple_slave("slave", 0x0000, 1000);

        // Connect clocks
        master_->master_interface_->clk(sys_clock_);
        slave_->slave_interface_->clk(sys_clock_);

        // Bind ports to signals
        bind_port_signal(&(master_->master_interface_->ports), wire_);
        bind_port_signal(&(slave_->slave_interface_->ports), wire_);
    }

    ~Simple_system() {
        delete master_;
        delete slave_;
    }
};

#endif // SIMPLE_SYSTEM_H
