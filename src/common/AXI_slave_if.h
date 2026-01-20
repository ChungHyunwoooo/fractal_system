#ifndef AXI_SLAVE_IF_H
#define AXI_SLAVE_IF_H

#include "AXI_SIGNAL_PORTS.h"
#include <map>
#include <queue>
#include <iostream>

/**
 * AXI Slave Interface Module
 *
 * Implements the slave side of AXI4 protocol.
 * Responds to master requests with data or acknowledgments.
 */
SC_MODULE(AXI_slave_if) {
public:
    // Clock input
    sc_in<bool> clk;

    // AXI ports
    SLAVE_PORTS ports;

    // Transaction metadata
    sc_uint<2> Rid;
    sc_uint<4> Rlen;
    sc_uint<32> read_buffer;

    sc_uint<2> Wid;
    sc_uint<4> Wlen;
    sc_uint<32> write_buffer;

    // Synchronization events
    sc_event read_reg_event;
    sc_event read_ready_event;
    sc_event get_read_data_event;
    sc_event set_read_data_event;

    sc_event write_reg_event;
    sc_event write_ready_event;
    sc_event set_write_data_event;
    sc_event write_resp_event;

    sc_event R_slave_event;
    sc_event W_slave_event;
    sc_event B_slave_event;

    // Address space configuration
    sc_uint<32> baseAddr;
    unsigned int addrRange;

    // Active transaction tracking (legacy, for backward compatibility)
    std::map<sc_uint<2>, AXITransaction*> activeWrites;
    std::map<sc_uint<2>, AXITransaction*> activeReads;

    // Pipeline transaction queues (AXI4 compliant)
    std::queue<AXITransaction*> readQueue;
    std::queue<AXITransaction*> writeQueue;
    sc_event queue_not_empty_read;
    sc_event queue_not_empty_write;

    /**
     * AR Channel process
     * Receives read address from master
     *
     * Pipeline implementation: AR channel is independent from R channel
     * Multiple outstanding read transactions are supported via readQueue
     */
    void sAR() {
        ports.ARREADY.write(0);
        wait(); // Initialize

        while (true) {
            do {
                wait(clk.posedge_event());
            } while (ports.ARVALID.read() == 0);

            auto* activeRead = new AXITransaction();
            activeRead->ID = ports.ARID.read();
            activeRead->addr = ports.ARADDR.read();
            activeRead->size = ports.ARSIZE.read();
            activeRead->type = ports.ARBURST.read();
            activeRead->len = ports.ARLEN.read();

            // Add to pipeline queue (AXI4 compliant)
            readQueue.push(activeRead);
            queue_not_empty_read.notify();
            read_reg_event.notify();  // Wake up slave modules

            // Immediately assert ARREADY (no wait for R channel!)
            ports.ARREADY.write(1);
            wait(clk.posedge_event());

            R_slave_event.notify();
            ports.ARREADY.write(0);
            wait(clk.posedge_event());

            wait();
        }
    }

    /**
     * R Channel process
     * Sends read data to master
     */
    void sR() {
        ports.RID.write(0);
        ports.RDATA.write(0);
        ports.RLAST.write(0);
        ports.RVALID.write(0);

        wait();

        while (true) {
            for (unsigned int i = 0; i < Rlen + 1; ++i) {
                sc_uint<32> data = read_buffer;
                bool rlast = (i == Rlen);

                ports.RID.write(Rid);
                ports.RDATA.write(data);
                ports.RVALID.write(1);
                ports.RLAST.write(rlast);

                do {
                    wait(clk.posedge_event());
                } while (ports.RREADY.read() == 0);

                get_read_data_event.notify();
                if (i != Rlen) {
                    wait(set_read_data_event);
                }
            }

            ports.RLAST.write(0);
            ports.RVALID.write(0);
            wait();
        }
    }

    /**
     * AW Channel process
     * Receives write address from master
     *
     * Pipeline implementation: AW channel is independent from W and B channels
     * Multiple outstanding write transactions are supported via writeQueue
     */
    void sAW() {
        ports.AWREADY.write(0);
        wait();

        while (true) {
            while (ports.AWVALID.read() == 0) {
                wait(clk.posedge_event());
            }

            auto* activeWrite = new AXITransaction();
            activeWrite->ID = ports.AWID.read();
            activeWrite->addr = ports.AWADDR.read();
            activeWrite->size = ports.AWSIZE.read();
            activeWrite->type = ports.AWBURST.read();
            activeWrite->len = ports.AWLEN.read();

            // Add to pipeline queue (AXI4 compliant)
            writeQueue.push(activeWrite);
            queue_not_empty_write.notify();
            write_reg_event.notify();  // Wake up slave modules

            // Immediately assert AWREADY (no wait for W/B channel!)
            ports.AWREADY.write(1);
            wait(clk.posedge_event());

            ports.AWREADY.write(0);
            W_slave_event.notify();

            wait();
        }
    }

    /**
     * W Channel process
     * Receives write data from master
     */
    void sW() {
        ports.WREADY.write(0);
        wait();

        while (true) {
            for (unsigned int i = 0; i < Wlen + 1; ++i) {
                ports.WREADY.write(1);

                do {
                    wait(clk.posedge_event());
                } while (ports.WVALID.read() == 0);

                write_buffer = ports.WDATA.read();
                set_write_data_event.notify();

                ports.WREADY.write(0);
                if (i != Rlen) {
                    wait(write_resp_event);
                }
            }

            B_slave_event.notify();
            ports.WREADY.write(0);
            wait();
        }
    }

    /**
     * B Channel process
     * Sends write response to master
     *
     * Uses Wid set by slave module (no queue needed)
     */
    void sB() {
        ports.BVALID.write(0);
        wait();

        while (true) {
            // Use Wid set by slave module during W channel processing
            ports.BID.write(Wid);
            ports.BVALID.write(1);

            do {
                wait(clk.posedge_event());
            } while (ports.BREADY.read() == 0);

            ports.BVALID.write(0);
            wait();
        }
    }

    /**
     * Calculate next burst address
     *
     * Supports three burst types:
     * - FIXED: Address stays the same
     * - INCR: Address increments
     * - WRAP: Address wraps at boundary
     */
    sc_uint<32> burst_addr_change(
        sc_uint<32> current_addr,
        sc_uint<32> start_addr,
        sc_uint<3> bytes,
        sc_uint<2> type,
        sc_uint<4> burst_len
    ) {
        sc_uint<32> n_addr;
        sc_uint<32> wrap_boundary = (start_addr / (bytes * burst_len + 1)) * (bytes * burst_len + 1);
        sc_uint<32> address_n = wrap_boundary + (bytes * burst_len);

        switch (type) {
        case 0: // FIXED
            n_addr = start_addr;
            break;

        case 1: // INCR
            n_addr = current_addr + ((sc_uint<32>)1 << bytes);
            break;

        case 2: // WRAP
            if (current_addr + bytes == address_n) {
                n_addr = wrap_boundary;
            } else {
                n_addr = current_addr + bytes;
            }
            break;

        case 3: // Reserved
        default:
#ifdef VERBOSE
            std::cout << sc_time_stamp() << " Burst type error" << std::endl;
#endif
            n_addr = current_addr;
            break;
        }

        return n_addr;
    }

    // Constructor
    SC_HAS_PROCESS(AXI_slave_if);

    AXI_slave_if(sc_module_name _name, sc_uint<32> base_address, unsigned int address_range)
        : sc_module(_name), baseAddr(base_address), addrRange(address_range) {

        SC_THREAD(sAR);
        sensitive << ports.ARVALID;

        SC_THREAD(sR);
        sensitive << R_slave_event;

        SC_THREAD(sAW);
        sensitive << ports.AWVALID;

        SC_THREAD(sW);
        sensitive << W_slave_event;

        SC_THREAD(sB);
        sensitive << B_slave_event;
    }
};

#endif // AXI_SLAVE_IF_H
