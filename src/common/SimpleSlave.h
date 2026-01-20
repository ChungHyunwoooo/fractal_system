#ifndef SIMPLE_SLAVE_H
#define SIMPLE_SLAVE_H

#include "AXI_slave_if.h"

/**
 * Simple Slave Module
 *
 * Acts as a simple memory with AXI interface.
 * Responds to read and write transactions.
 */
SC_MODULE(simple_slave) {
    AXI_slave_if* slave_interface_;
    sc_uint<32> base_address_;

    // Internal memory
    sc_uint<8>* registers_;
    unsigned int register_num_;

    unsigned int slave_read_delay_;
    unsigned int slave_write_delay_;

    /**
     * Read data process
     * Retrieves data from internal memory and sends to master
     */
    void GetSlaveData() {
        wait();

        while (true) {
            // Check if queue has pending transactions
            if (slave_interface_->readQueue.empty()) {
                // No transactions in queue - wait for next
                wait(slave_interface_->queue_not_empty_read);
                continue;
            }

            // Get transaction from queue (FIFO order)
            AXITransaction* trans = slave_interface_->readQueue.front();
            slave_interface_->readQueue.pop();

            // Slave read delay simulation
            for (unsigned int j = 0; j < slave_read_delay_ + 1; ++j) {
                if (j == slave_read_delay_) {
                    slave_interface_->read_ready_event.notify();
                }
                wait(slave_interface_->clk.posedge_event());
            }

            sc_uint<32> start_addr = trans->addr;
            sc_uint<3> byte_size = trans->size;
            sc_uint<2> type = trans->type;
            sc_uint<4> len = trans->len;
            sc_uint<32> addr = start_addr;

            slave_interface_->Rlen = len;
            slave_interface_->Rid = trans->ID;

            sc_uint<32> tmp_data;
            for (unsigned int i = 0; i < len + 1; ++i) {
                sc_uint<32> offset = addr - base_address_;

                // Read 4 bytes from memory
                tmp_data.range(31, 24) = registers_[offset + 3];
                tmp_data.range(23, 16) = registers_[offset + 2];
                tmp_data.range(15, 8) = registers_[offset + 1];
                tmp_data.range(7, 0) = registers_[offset];

                addr = slave_interface_->burst_addr_change(addr, start_addr, byte_size, type, len);

                slave_interface_->read_buffer = tmp_data;
                slave_interface_->set_read_data_event.notify();
                wait(slave_interface_->get_read_data_event);
            }

            // Transaction complete - free memory
            delete trans;
            wait();
        }
    }

    /**
     * Write data process
     * Receives data from master and stores in internal memory
     */
    void SetSlaveData() {
        wait();

        while (true) {
            // Check if queue has pending transactions
            if (slave_interface_->writeQueue.empty()) {
                // No transactions in queue - wait for next
                wait(slave_interface_->queue_not_empty_write);
                continue;
            }

            // Get transaction from queue (FIFO order)
            AXITransaction* trans = slave_interface_->writeQueue.front();
            slave_interface_->writeQueue.pop();

            // Slave write delay simulation
            for (unsigned int j = 0; j < slave_write_delay_ + 1; ++j) {
                wait(slave_interface_->clk.posedge_event());
            }

            sc_uint<32> start_addr = trans->addr;
            sc_uint<3> byte_size = trans->size;
            sc_uint<2> type = trans->type;
            sc_uint<4> len = trans->len;
            sc_uint<32> addr = start_addr;

            slave_interface_->Wid = trans->ID;
            slave_interface_->Wlen = len;
            slave_interface_->write_ready_event.notify();

            for (unsigned int i = 0; i < len + 1; ++i) {
                wait(slave_interface_->set_write_data_event);

                sc_uint<32> offset = addr - base_address_;
                sc_uint<32> tmp_data = slave_interface_->write_buffer;

                // Write 4 bytes to memory
                registers_[offset + 0] = tmp_data.range(7, 0);
                registers_[offset + 1] = tmp_data.range(15, 8);
                registers_[offset + 2] = tmp_data.range(23, 16);
                registers_[offset + 3] = tmp_data.range(31, 24);

                addr = slave_interface_->burst_addr_change(addr, start_addr, byte_size, type, len);
                slave_interface_->write_resp_event.notify();
            }

            // Transaction complete - free memory
            delete trans;
            wait();
        }
    }

    // Constructor
    SC_HAS_PROCESS(simple_slave);

    simple_slave(sc_module_name _name, sc_uint<32> b_addr, unsigned int addr_size)
        : sc_module(_name), base_address_(b_addr) {

        slave_interface_ = new AXI_slave_if("simple_slave_if", b_addr, addr_size);

        slave_read_delay_ = 0;
        slave_write_delay_ = 0;

        register_num_ = addr_size >> 2;
        registers_ = new sc_uint<8>[register_num_];

        // Initialize memory with test pattern
        for (unsigned int j = 0; j < register_num_; j += 4) {
            registers_[j] = j + 1;
        }

        SC_THREAD(SetSlaveData);
        sensitive << slave_interface_->write_reg_event;

        SC_THREAD(GetSlaveData);
        sensitive << slave_interface_->read_reg_event;
    }

    ~simple_slave() {
        delete[] registers_;
        delete slave_interface_;
    }
};

#endif // SIMPLE_SLAVE_H
