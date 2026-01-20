#ifndef AXI_MASTER_IF_H
#define AXI_MASTER_IF_H

#include "AXI_SIGNAL_PORTS.h"
#include <map>
#include <iostream>

/**
 * AXI Master Interface Module
 *
 * Implements the master side of AXI4 protocol with five channels:
 * - AR: Address Read
 * - R:  Read Data
 * - AW: Address Write
 * - W:  Write Data
 * - B:  Write Response
 */
SC_MODULE(AXI_master_if) {
public:
    // Clock input
    sc_in<bool> clk{"Master_if_clk"};

    // AXI ports
    MASTER_PORTS ports;

    // Data buffers
    sc_uint<32> read_buffer[16];
    sc_uint<32> write_buffer[16];

    // Synchronization events
    sc_event AR_master_event;
    sc_event R_master_event;
    sc_event read_transfer_done;

    sc_event AW_master_event;
    sc_event W_master_event;
    sc_event B_master_event;
    sc_event write_transfer_done;

    // Active transaction tracking
    std::map<sc_uint<2>, AXITransaction*> activeWrites;
    std::map<sc_uint<2>, AXITransaction*> activeReads;

    /**
     * AR Channel process
     * Sends read address to slave
     */
    void mAR() {
        wait(); // Initialize

        while (true) {
#ifdef VERBOSE
            std::cout << "\n===== " << name() << " Master AR Channel ("
                      << sc_time_stamp() << ") ====" << std::endl;
            std::cout << "AR Channel simulation process wake up" << std::endl;
#endif

            auto it = activeReads.begin();
            for (; it != activeReads.end(); ++it) {
                ports.ARID.write(it->second->ID);
                ports.ARADDR.write(it->second->addr);
                ports.ARSIZE.write(it->second->size);
                ports.ARBURST.write(it->second->type);
                ports.ARLEN.write(it->second->len);

                // AR Channel handshake
                ports.ARVALID.write(1);
                do {
                    wait(clk.posedge_event());
                } while (ports.ARREADY.read() == 0);

                // Transfer complete
                R_master_event.notify();
                ports.ARVALID.write(0);
            }

            wait(); // Wait for next AR event
        }
    }

    /**
     * R Channel process
     * Receives read data from slave
     */
    void mR() {
        wait(); // Initialize

        while (true) {
            auto it = activeReads.begin();

            if (it == activeReads.end()) {
                std::cout << "[" << sc_time_stamp() << "] Read transfer error occurred" << std::endl;
                std::cout << "activeReads is empty" << std::endl;
                exit(0);
            }

            sc_uint<4> len = it->second->len;
            for (unsigned int i = 0; i < len + 1; ++i) {
                ports.RREADY.write(1);
                do {
                    wait(clk.posedge_event());
                } while (ports.RVALID.read() == 0);

                read_buffer[i] = ports.RDATA.read();
                ports.RREADY.write(0);
            }

            read_transfer_done.notify();
            wait(); // Wait for next R event
        }
    }

    /**
     * AW Channel process
     * Sends write address to slave
     */
    void mAW() {
        // Initialize outputs
        ports.AWID.write(0);
        ports.AWADDR.write(0);
        ports.AWLEN.write(0);
        ports.AWSIZE.write(0);
        ports.AWBURST.write(0);
        ports.AWVALID.write(0);

        wait(); // Initialize

        while (true) {
            auto it = activeWrites.begin();

            for (; it != activeWrites.end(); ++it) {
                ports.AWID.write(it->second->ID);
                ports.AWADDR.write(it->second->addr);
                ports.AWSIZE.write(it->second->size);
                ports.AWBURST.write(it->second->type);
                ports.AWLEN.write(it->second->len);
                ports.AWVALID.write(1);

                do {
                    wait(clk.posedge_event());
                } while (ports.AWREADY == 0);

                W_master_event.notify();
                ports.AWVALID.write(0);
                wait(clk.posedge_event());
            }

            wait(); // Wait for next AW event
        }
    }

    /**
     * W Channel process
     * Sends write data to slave
     */
    void mW() {
        ports.WVALID.write(0);
        wait();

        while (true) {
#ifdef VERBOSE
            std::cout << "\n===== " << name() << " Master W Channel ("
                      << sc_time_stamp() << ") ====" << std::endl;
            std::cout << "   W Channel simulation process wake up" << std::endl;
#endif

            auto it = activeWrites.begin();
            if (it == activeWrites.end()) {
                std::cout << "[" << sc_time_stamp() << "] Write transfer error occurred" << std::endl;
                std::cout << "activeWrites is empty" << std::endl;
                exit(0);
            }

            for (; it != activeWrites.end(); ++it) {
                sc_uint<2> master_id = it->second->ID;
                sc_uint<4> len = it->second->len;

                for (unsigned int i = 0; i < len + 1; ++i) {
                    bool wlast = (i == len);

                    ports.WID.write(master_id);
                    ports.WDATA.write(write_buffer[i]);
                    ports.WLAST.write(wlast);
                    ports.WVALID.write(1);

                    do {
                        wait(clk.posedge_event());
                    } while (ports.WREADY.read() == 0);
                }

                B_master_event.notify();
                ports.WVALID.write(0);
                ports.WLAST.write(0);
            }

            wait(); // Wait for next W event
        }
    }

    /**
     * B Channel process
     * Receives write response from slave
     */
    void mB() {
        ports.BREADY.write(0);
        wait();

        while (true) {
            ports.BREADY.write(1);
            do {
                wait(clk.posedge_event());
            } while (ports.BVALID == 0);

            ports.BREADY.write(0);
            write_transfer_done.notify();

            wait(); // Wait for next B event
        }
    }

    /**
     * Master write - single data
     */
    int master_write(sc_uint<2> ID, sc_uint<32> addr, sc_uint<32> data,
                     sc_uint<3> size, sc_uint<2> burst, sc_uint<4> len) {
        auto* activeWrite = new AXITransaction;
        activeWrite->ID = ID;
        activeWrite->addr = addr;
        activeWrite->size = size;
        activeWrite->type = burst;
        activeWrite->len = len;

        write_buffer[0] = data;

        activeWrites[ID] = activeWrite;
        AW_master_event.notify();
        wait(write_transfer_done);

        return 0;
    }

    /**
     * Master write - burst data
     */
    int master_write(sc_uint<2> ID, sc_uint<32> addr, sc_uint<32>* data,
                     sc_uint<3> size, sc_uint<2> burst, sc_uint<4> len) {
        auto* activeWrite = new AXITransaction;
        activeWrite->ID = ID;
        activeWrite->addr = addr;
        activeWrite->size = size;
        activeWrite->type = burst;
        activeWrite->len = len;

        for (unsigned int i = 0; i < len + 1; ++i) {
            write_buffer[i] = data[i];
        }

        activeWrites[ID] = activeWrite;
        AW_master_event.notify();
        wait(write_transfer_done);

        return 0;
    }

    /**
     * Master read
     */
    sc_uint<32>* master_read(sc_uint<2> ID, sc_uint<32> addr,
                             sc_uint<3> size, sc_uint<2> burst, sc_uint<4> len) {
        auto* activeRead = new AXITransaction();
        activeRead->ID = ID;
        activeRead->addr = addr;
        activeRead->size = size;
        activeRead->type = burst;
        activeRead->len = len;

        activeReads[ID] = activeRead;

        AR_master_event.notify();
        wait(read_transfer_done);

        return read_buffer;
    }

    SC_CTOR(AXI_master_if) {
        SC_THREAD(mAR);
        sensitive << AR_master_event;

        SC_THREAD(mR);
        sensitive << R_master_event;

        SC_THREAD(mAW);
        sensitive << AW_master_event;

        SC_THREAD(mW);
        sensitive << W_master_event;

        SC_THREAD(mB);
        sensitive << B_master_event;
    }
};

#endif // AXI_MASTER_IF_H
