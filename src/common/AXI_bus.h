#ifndef AXI_BUS_H
#define AXI_BUS_H

#include "AXI_SIGNAL_PORTS.h"
#include "Memory_map.h"
#include <map>
#include <string>

/**
 * AXI Bus Arbiter
 *
 * Implements multi-master, multi-slave AXI interconnect with:
 * - Transaction arbitration
 * - Address decoding
 * - Channel routing
 * - Round-robin fairness
 */
class AXI_BUS : public sc_module {
public:
    sc_in<bool> clk;

    SLAVE_PORTS* mPorts;   // Master-side ports (slave interface)
    MASTER_PORTS* sPorts;  // Slave-side ports (master interface)

    unsigned int master_num;
    unsigned int slave_num;

    struct MasterTransactionCount {
        unsigned int read = 0;
        unsigned int write = 0;
    };

    MasterTransactionCount* trans_counter;

    struct MemoryMap {
        int base_addr;
        int addr_size;
        int slave_id;
    };

    MemoryMap s_mm[16];

    // Transaction queues for each phase
    std::map<sc_uint<2>, AXITransaction*> readReq;    // AR phase
    std::map<sc_uint<2>, AXITransaction*> readData;   // R phase
    std::map<sc_uint<2>, AXITransaction*> writeReq;   // AW phase
    std::map<sc_uint<2>, AXITransaction*> writeData;  // W phase
    std::map<sc_uint<2>, AXITransaction*> writeB;     // B phase

    SC_HAS_PROCESS(AXI_BUS);

    AXI_BUS(sc_module_name name_, int master_num, int slave_num)
        : sc_module(name_), master_num(master_num), slave_num(slave_num) {

        mPorts = new SLAVE_PORTS[master_num];
        trans_counter = new MasterTransactionCount[master_num];
        sPorts = new MASTER_PORTS[slave_num];

        SC_METHOD(arbitrate);
        sensitive << clk.pos();

        // Add master port sensitivity
        for (int i = 0; i < master_num; ++i) {
            sensitive << mPorts[i].ARVALID << mPorts[i].RVALID;
            sensitive << mPorts[i].AWVALID << mPorts[i].WVALID << mPorts[i].WDATA;
            sensitive << mPorts[i].BREADY;
        }

        // Add slave port sensitivity
        for (int i = 0; i < slave_num; ++i) {
            sensitive << sPorts[i].ARREADY << sPorts[i].RVALID << sPorts[i].RDATA;
            sensitive << sPorts[i].AWREADY << sPorts[i].WREADY << sPorts[i].BVALID;
        }

        set_memory_map();
    }

    ~AXI_BUS() {
        delete[] mPorts;
        delete[] trans_counter;
        delete[] sPorts;
    }

    /**
     * Main arbitration logic
     * Handles all five AXI channels
     */
    void arbitrate();

    /**
     * Check if transaction already exists
     */
    bool is_duplicate_transaction(int port, sc_uint<2> id, sc_uint<32> addr,
                                   std::map<sc_uint<2>, AXITransaction*>& queue);

    /**
     * Arbitrate transactions with same destination
     */
    void arbitrate_conflicts(std::map<sc_uint<2>, AXITransaction*>& queue);

    /**
     * Process read address channel
     */
    void process_read_address();

    /**
     * Process read data channel
     */
    void process_read_data();

    /**
     * Process write address channel
     */
    void process_write_address();

    /**
     * Process write data channel
     */
    void process_write_data();

    /**
     * Process write response channel
     */
    void process_write_response();

    /**
     * Channel synchronization functions
     */
    void sync_master_n_slave_ar(int master, int slave);
    void sync_master_n_slave_r(int master, int slave);
    void sync_master_n_slave_aw(int master, int slave);
    void sync_master_n_slave_w(int master, int slave);
    void sync_master_n_slave_b(int master, int slave);

    /**
     * Find slave ID from address
     */
    int find_slave_id(int addr);

    /**
     * Initialize memory map
     */
    void set_memory_map();
};

// Implementation
inline void AXI_BUS::arbitrate() {
    // Detect new read transactions
    for (unsigned int i = 0; i < master_num; ++i) {
        if (mPorts[i].ARVALID.read() == 1) {
            sc_uint<2> new_id = mPorts[i].ARID.read();
            sc_uint<32> new_addr = mPorts[i].ARADDR.read();

            if (!is_duplicate_transaction(i, new_id, new_addr, readReq) &&
                !is_duplicate_transaction(i, new_id, new_addr, readData)) {

                auto* trans = new AXITransaction();
                trans->ID = new_id;
                trans->addr = new_addr;
                trans->bus_allow = true;
                readReq[i] = trans;
                trans_counter[i].read++;
            }
        }

        // Detect new write transactions
        if (mPorts[i].AWVALID.read() == 1) {
            sc_uint<2> new_id = mPorts[i].AWID.read();
            sc_uint<32> new_addr = mPorts[i].AWADDR.read();

            if (!is_duplicate_transaction(i, new_id, new_addr, writeReq) &&
                !is_duplicate_transaction(i, new_id, new_addr, writeData) &&
                !is_duplicate_transaction(i, new_id, new_addr, writeB)) {

                auto* trans = new AXITransaction();
                trans->ID = new_id;
                trans->addr = new_addr;
                trans->bus_allow = true;
                writeReq[i] = trans;
                trans_counter[i].write++;
            }
        }
    }

    // Process all channels
    process_read_address();
    process_read_data();
    process_write_address();
    process_write_data();
    process_write_response();
}

inline bool AXI_BUS::is_duplicate_transaction(
    int port, sc_uint<2> id, sc_uint<32> addr,
    std::map<sc_uint<2>, AXITransaction*>& queue) {

    if (queue.empty()) return false;

    auto it = queue.find(port);
    if (it != queue.end()) {
        if (it->second->ID == id && it->second->addr == addr) {
            return true;
        }
    }
    return false;
}

inline void AXI_BUS::arbitrate_conflicts(std::map<sc_uint<2>, AXITransaction*>& queue) {
    for (auto i = queue.begin(); i != queue.end(); ++i) {
        auto j = i;
        ++j;
        for (; j != queue.end(); ++j) {
            if (find_slave_id(i->second->addr) == find_slave_id(j->second->addr)) {
                if (trans_counter[i->first].read <= trans_counter[j->first].read) {
                    j->second->bus_allow = false;
                } else {
                    i->second->bus_allow = false;
                }
            }
        }
    }
}

inline void AXI_BUS::process_read_address() {
    if (readReq.empty()) return;

    arbitrate_conflicts(readReq);

    for (auto it = readReq.begin(); it != readReq.end();) {
        if (!it->second->bus_allow) {
            it->second->bus_allow = true;
            ++it;
            continue;
        }

        sc_uint<2> master_port = it->first;
        int slave_id = find_slave_id(it->second->addr);

        sync_master_n_slave_ar(master_port, slave_id);

        if (mPorts[master_port].ARVALID.read() == 1 &&
            mPorts[master_port].ARREADY.read() == 1 &&
            sPorts[slave_id].ARVALID.read() == 1) {
            it->second->ar_released = true;
        }

        if (it->second->ar_released && mPorts[master_port].ARVALID.read() == 0) {
            readData[master_port] = it->second;
            it = readReq.erase(it);
        } else {
            ++it;
        }
    }
}

inline void AXI_BUS::process_read_data() {
    if (readData.empty()) return;

    arbitrate_conflicts(readData);

    for (auto it = readData.begin(); it != readData.end();) {
        if (!it->second->bus_allow) {
            it->second->bus_allow = true;
            ++it;
            continue;
        }

        sc_uint<2> master_port = it->first;
        int slave_id = find_slave_id(it->second->addr);

        sync_master_n_slave_r(master_port, slave_id);

        if (sPorts[slave_id].RVALID.read() == 1 &&
            mPorts[master_port].RLAST.read() == 1 &&
            mPorts[master_port].RVALID.read() == 1 &&
            sPorts[slave_id].RREADY.read() == 1) {
            it->second->r_released = true;
        }

        if (it->second->r_released && mPorts[master_port].RVALID.read() == 0) {
            delete it->second;
            it = readData.erase(it);
        } else {
            ++it;
        }
    }
}

inline void AXI_BUS::process_write_address() {
    if (writeReq.empty()) return;

    arbitrate_conflicts(writeReq);

    for (auto it = writeReq.begin(); it != writeReq.end();) {
        if (!it->second->bus_allow) {
            it->second->bus_allow = true;
            ++it;
            continue;
        }

        sc_uint<2> master_port = it->first;
        int slave_id = find_slave_id(it->second->addr);

        sync_master_n_slave_aw(master_port, slave_id);

        if (mPorts[master_port].AWVALID.read() == 1 &&
            mPorts[master_port].AWREADY.read() == 1 &&
            sPorts[slave_id].AWVALID.read() == 1) {
            it->second->aw_released = true;
        }

        if (it->second->aw_released && mPorts[master_port].AWVALID.read() == 0) {
            writeData[master_port] = it->second;
            it = writeReq.erase(it);
        } else {
            ++it;
        }
    }
}

inline void AXI_BUS::process_write_data() {
    if (writeData.empty()) return;

    arbitrate_conflicts(writeData);

    for (auto it = writeData.begin(); it != writeData.end();) {
        if (!it->second->bus_allow) {
            it->second->bus_allow = true;
            ++it;
            continue;
        }

        sc_uint<2> master_port = it->first;
        int slave_id = find_slave_id(it->second->addr);

        sync_master_n_slave_w(master_port, slave_id);

        if (mPorts[master_port].WVALID.read() == 1 &&
            mPorts[master_port].WLAST.read() == 1 &&
            sPorts[slave_id].WREADY.read() == 1) {
            it->second->w_released = true;
        }

        if (it->second->w_released && sPorts[slave_id].WVALID.read() == 0) {
            writeB[master_port] = it->second;
            it = writeData.erase(it);
        } else {
            ++it;
        }
    }
}

inline void AXI_BUS::process_write_response() {
    if (writeB.empty()) return;

    arbitrate_conflicts(writeB);

    for (auto it = writeB.begin(); it != writeB.end();) {
        if (!it->second->bus_allow) {
            it->second->bus_allow = true;
            ++it;
            continue;
        }

        sc_uint<2> master_port = it->first;
        int slave_id = find_slave_id(it->second->addr);

        sync_master_n_slave_b(master_port, slave_id);

        if (sPorts[slave_id].BVALID.read() == 1 &&
            mPorts[master_port].BREADY.read() == 1) {
            it->second->b_released = true;
        }

        if (it->second->b_released && mPorts[master_port].BVALID.read() == 0) {
            delete it->second;
            it = writeB.erase(it);
        } else {
            ++it;
        }
    }
}

inline void AXI_BUS::sync_master_n_slave_ar(int master, int slave) {
    sPorts[slave].ARID.write(mPorts[master].ARID.read());
    sPorts[slave].ARADDR.write(mPorts[master].ARADDR.read());
    sPorts[slave].ARLEN.write(mPorts[master].ARLEN.read());
    sPorts[slave].ARSIZE.write(mPorts[master].ARSIZE.read());
    sPorts[slave].ARBURST.write(mPorts[master].ARBURST.read());
    sPorts[slave].ARVALID.write(mPorts[master].ARVALID.read());
    mPorts[master].ARREADY.write(sPorts[slave].ARREADY.read());
}

inline void AXI_BUS::sync_master_n_slave_r(int master, int slave) {
    sPorts[slave].RREADY.write(mPorts[master].RREADY.read());
    mPorts[master].RID.write(sPorts[slave].RID.read());
    mPorts[master].RDATA.write(sPorts[slave].RDATA.read());
    mPorts[master].RLAST.write(sPorts[slave].RLAST.read());
    mPorts[master].RVALID.write(sPorts[slave].RVALID.read());
}

inline void AXI_BUS::sync_master_n_slave_aw(int master, int slave) {
    sPorts[slave].AWID.write(mPorts[master].AWID.read());
    sPorts[slave].AWADDR.write(mPorts[master].AWADDR.read());
    sPorts[slave].AWLEN.write(mPorts[master].AWLEN.read());
    sPorts[slave].AWSIZE.write(mPorts[master].AWSIZE.read());
    sPorts[slave].AWBURST.write(mPorts[master].AWBURST.read());
    sPorts[slave].AWVALID.write(mPorts[master].AWVALID.read());
    mPorts[master].AWREADY.write(sPorts[slave].AWREADY.read());
}

inline void AXI_BUS::sync_master_n_slave_w(int master, int slave) {
    sPorts[slave].WID.write(mPorts[master].WID.read());
    sPorts[slave].WDATA.write(mPorts[master].WDATA.read());
    sPorts[slave].WLAST.write(mPorts[master].WLAST.read());
    sPorts[slave].WVALID.write(mPorts[master].WVALID.read());
    mPorts[master].WREADY.write(sPorts[slave].WREADY.read());
}

inline void AXI_BUS::sync_master_n_slave_b(int master, int slave) {
    mPorts[master].BID.write(sPorts[slave].BID.read());
    sPorts[slave].BREADY.write(mPorts[master].BREADY.read());
    mPorts[master].BVALID.write(sPorts[slave].BVALID.read());
}

inline int AXI_BUS::find_slave_id(int addr) {
    for (unsigned int i = 0; i < slave_num; ++i) {
        if (s_mm[i].base_addr <= addr &&
            addr < s_mm[i].base_addr + s_mm[i].addr_size) {
            return i;
        }
    }
    return -1;
}

inline void AXI_BUS::set_memory_map() {
    for (int i = 0; i < 16; ++i) {
        s_mm[i].slave_id = i;
    }

    s_mm[0].base_addr = SLAVE_BASE_ADDR_00;
    s_mm[0].addr_size = SLAVE_ADDR_SIZE_00;

    s_mm[1].base_addr = SLAVE_BASE_ADDR_01;
    s_mm[1].addr_size = SLAVE_ADDR_SIZE_01;

    s_mm[2].base_addr = SLAVE_BASE_ADDR_02;
    s_mm[2].addr_size = SLAVE_ADDR_SIZE_02;

    s_mm[3].base_addr = SLAVE_BASE_ADDR_03;
    s_mm[3].addr_size = SLAVE_ADDR_SIZE_03;

    s_mm[4].base_addr = SLAVE_BASE_ADDR_04;
    s_mm[4].addr_size = SLAVE_ADDR_SIZE_04;

    s_mm[5].base_addr = SLAVE_BASE_ADDR_05;
    s_mm[5].addr_size = SLAVE_ADDR_SIZE_05;

    s_mm[6].base_addr = SLAVE_BASE_ADDR_06;
    s_mm[6].addr_size = SLAVE_ADDR_SIZE_06;

    s_mm[7].base_addr = SLAVE_BASE_ADDR_07;
    s_mm[7].addr_size = SLAVE_ADDR_SIZE_07;

    s_mm[8].base_addr = SLAVE_BASE_ADDR_08;
    s_mm[8].addr_size = SLAVE_ADDR_SIZE_08;

    s_mm[9].base_addr = SLAVE_BASE_ADDR_09;
    s_mm[9].addr_size = SLAVE_ADDR_SIZE_09;

    s_mm[10].base_addr = SLAVE_BASE_ADDR_10;
    s_mm[10].addr_size = SLAVE_ADDR_SIZE_10;

    s_mm[11].base_addr = SLAVE_BASE_ADDR_11;
    s_mm[11].addr_size = SLAVE_ADDR_SIZE_11;

    s_mm[12].base_addr = SLAVE_BASE_ADDR_12;
    s_mm[12].addr_size = SLAVE_ADDR_SIZE_12;

    s_mm[13].base_addr = SLAVE_BASE_ADDR_13;
    s_mm[13].addr_size = SLAVE_ADDR_SIZE_13;

    s_mm[14].base_addr = SLAVE_BASE_ADDR_14;
    s_mm[14].addr_size = SLAVE_ADDR_SIZE_14;

    s_mm[15].base_addr = SLAVE_BASE_ADDR_15;
    s_mm[15].addr_size = SLAVE_ADDR_SIZE_15;
}

#endif // AXI_BUS_H
