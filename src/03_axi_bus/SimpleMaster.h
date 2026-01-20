#ifndef SIMPLE_MASTER_03_H
#define SIMPLE_MASTER_03_H

#include "AXI_master_if.h"

/**
 * Simple Master Module (with configurable ID)
 *
 * Test module that generates AXI transactions.
 * Writes data to addresses 0-15, then reads them back.
 */
SC_MODULE(simple_master) {
    AXI_master_if* master_interface_;
    sc_uint<2> master_id_;

    /**
     * Main test execution process
     */
    void Execute() {
        wait();

        std::cout << sc_time_stamp() << " Simple master execute start!!" << std::endl;

        for (int i = 0; i < 16; ++i) {
            // Write one 32-bit data
            std::cout << sc_time_stamp() << " master write: " << i
                      << " address: " << i << std::endl;
            master_interface_->master_write(master_id_, i, i, 2, 1, 0);

            // Read back the data
            sc_uint<32>* buff = master_interface_->master_read(master_id_, i, 2, 1, 0);
            std::cout << sc_time_stamp() << " data: " << buff[0]
                      << " address: " << i << std::endl;
        }

        std::cout << sc_time_stamp() << " Simple master execute end!!" << std::endl;
        sc_stop();
    }

    // Default constructor
    SC_CTOR(simple_master) {
        master_id_ = 1;
        master_interface_ = new AXI_master_if("master_interface");

        SC_THREAD(Execute);
        sensitive << master_interface_->clk.pos();
    }

    // Constructor with custom ID
    simple_master(sc_module_name _name, sc_uint<2> ID) : sc_module(_name) {
        master_id_ = ID;
        master_interface_ = new AXI_master_if("master_interface");

        SC_THREAD(Execute);
        sensitive << master_interface_->clk.pos();
    }

    ~simple_master() {
        delete master_interface_;
    }
};

#endif // SIMPLE_MASTER_03_H
