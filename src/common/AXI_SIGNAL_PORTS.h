#ifndef AXI_SIGNAL_PORTS_H
#define AXI_SIGNAL_PORTS_H

#include <systemc.h>
#include <cstdio>

// #define VERBOSE  // Uncomment for detailed debug output

constexpr int SLAVE_WRITE_DELAY = 10;
constexpr int SLAVE_READ_DELAY = 10;

/**
 * AXI signal container
 * Contains all AXI4 protocol signals as sc_signals
 */
class AXI_SIGNALS {
public:
    // AR (Address Read) channel signals
    sc_signal<sc_uint<2>>  ARID;
    sc_signal<sc_uint<32>> ARADDR;
    sc_signal<sc_uint<4>>  ARLEN;
    sc_signal<sc_uint<3>>  ARSIZE;
    sc_signal<sc_uint<2>>  ARBURST;
    sc_signal<bool>        ARVALID;
    sc_signal<bool>        ARREADY;

    // R (Read Data) channel signals
    sc_signal<sc_uint<2>>  RID;
    sc_signal<sc_uint<32>> RDATA;
    sc_signal<bool>        RLAST;
    sc_signal<bool>        RVALID;
    sc_signal<bool>        RREADY;

    // AW (Address Write) channel signals
    sc_signal<sc_uint<2>>  AWID;
    sc_signal<sc_uint<32>> AWADDR;
    sc_signal<sc_uint<4>>  AWLEN;
    sc_signal<sc_uint<3>>  AWSIZE;
    sc_signal<sc_uint<2>>  AWBURST;
    sc_signal<bool>        AWVALID;
    sc_signal<bool>        AWREADY;

    // W (Write Data) channel signals
    sc_signal<sc_uint<2>>  WID;
    sc_signal<sc_uint<32>> WDATA;
    sc_signal<bool>        WLAST;
    sc_signal<bool>        WVALID;
    sc_signal<bool>        WREADY;

    // B (Write Response) channel signals
    sc_signal<sc_uint<2>>  BID;
    sc_signal<bool>        BVALID;
    sc_signal<bool>        BREADY;

    AXI_SIGNALS() = default;
};

/**
 * AXI slave port interface
 * Input ports for master-to-slave communication
 * Output ports for slave-to-master communication
 */
class SLAVE_PORTS {
public:
    // AR channel
    sc_in<sc_uint<2>>  ARID;
    sc_in<sc_uint<32>> ARADDR;
    sc_in<sc_uint<4>>  ARLEN;
    sc_in<sc_uint<3>>  ARSIZE;
    sc_in<sc_uint<2>>  ARBURST;
    sc_in<bool>        ARVALID;
    sc_out<bool>       ARREADY;

    // R channel
    sc_out<sc_uint<2>>  RID;
    sc_out<sc_uint<32>> RDATA;
    sc_out<bool>        RLAST;
    sc_out<bool>        RVALID;
    sc_in<bool>         RREADY;

    // AW channel
    sc_in<sc_uint<2>>  AWID;
    sc_in<sc_uint<32>> AWADDR;
    sc_in<sc_uint<4>>  AWLEN;
    sc_in<sc_uint<3>>  AWSIZE;
    sc_in<sc_uint<2>>  AWBURST;
    sc_in<bool>        AWVALID;
    sc_out<bool>       AWREADY;

    // W channel
    sc_in<sc_uint<2>>  WID;
    sc_in<sc_uint<32>> WDATA;
    sc_in<bool>        WLAST;
    sc_in<bool>        WVALID;
    sc_out<bool>       WREADY;

    // B channel
    sc_out<sc_uint<2>> BID;
    sc_out<bool>       BVALID;
    sc_in<bool>        BREADY;

    SLAVE_PORTS() = default;
};

/**
 * AXI master port interface
 * Output ports for master-to-slave communication
 * Input ports for slave-to-master communication
 */
class MASTER_PORTS {
public:
    // AR channel
    sc_out<sc_uint<2>>  ARID;
    sc_out<sc_uint<32>> ARADDR;
    sc_out<sc_uint<4>>  ARLEN;
    sc_out<sc_uint<3>>  ARSIZE;
    sc_out<sc_uint<2>>  ARBURST;
    sc_out<bool>        ARVALID;
    sc_in<bool>         ARREADY;

    // R channel
    sc_in<sc_uint<2>>  RID;
    sc_in<sc_uint<32>> RDATA;
    sc_in<bool>        RLAST;
    sc_in<bool>        RVALID;
    sc_out<bool>       RREADY;

    // AW channel
    sc_out<sc_uint<2>>  AWID;
    sc_out<sc_uint<32>> AWADDR;
    sc_out<sc_uint<4>>  AWLEN;
    sc_out<sc_uint<3>>  AWSIZE;
    sc_out<sc_uint<2>>  AWBURST;
    sc_out<bool>        AWVALID;
    sc_in<bool>         AWREADY;

    // W channel
    sc_out<sc_uint<2>> WID;
    sc_out<sc_uint<32>> WDATA;
    sc_out<bool>       WLAST;
    sc_out<bool>       WVALID;
    sc_in<bool>        WREADY;

    // B channel
    sc_in<sc_uint<2>> BID;
    sc_in<bool>       BVALID;
    sc_out<bool>      BREADY;

    MASTER_PORTS() = default;
};

/**
 * AXI transaction descriptor
 * Stores all information about a single AXI transaction
 */
class AXITransaction {
public:
    sc_uint<4>  ID;
    sc_uint<32> addr;
    sc_uint<3>  size;
    sc_uint<2>  type;
    sc_uint<4>  len;

    bool bus_allow = false;
    bool ar_released = false;
    bool r_released = false;
    bool aw_released = false;
    bool w_released = false;
    bool b_released = false;
};

/**
 * Bind master ports to AXI signals
 */
void bind_port_signal(MASTER_PORTS* ports, AXI_SIGNALS& signals) {
    ports->ARID(signals.ARID);
    ports->ARADDR(signals.ARADDR);
    ports->ARLEN(signals.ARLEN);
    ports->ARSIZE(signals.ARSIZE);
    ports->ARBURST(signals.ARBURST);
    ports->ARVALID(signals.ARVALID);
    ports->ARREADY(signals.ARREADY);

    ports->RID(signals.RID);
    ports->RDATA(signals.RDATA);
    ports->RLAST(signals.RLAST);
    ports->RVALID(signals.RVALID);
    ports->RREADY(signals.RREADY);

    ports->AWID(signals.AWID);
    ports->AWADDR(signals.AWADDR);
    ports->AWLEN(signals.AWLEN);
    ports->AWSIZE(signals.AWSIZE);
    ports->AWBURST(signals.AWBURST);
    ports->AWVALID(signals.AWVALID);
    ports->AWREADY(signals.AWREADY);

    ports->WID(signals.WID);
    ports->WDATA(signals.WDATA);
    ports->WLAST(signals.WLAST);
    ports->WVALID(signals.WVALID);
    ports->WREADY(signals.WREADY);

    ports->BID(signals.BID);
    ports->BVALID(signals.BVALID);
    ports->BREADY(signals.BREADY);
}

/**
 * Bind slave ports to AXI signals
 */
void bind_port_signal(SLAVE_PORTS* ports, AXI_SIGNALS& signals) {
    ports->ARID(signals.ARID);
    ports->ARADDR(signals.ARADDR);
    ports->ARLEN(signals.ARLEN);
    ports->ARSIZE(signals.ARSIZE);
    ports->ARBURST(signals.ARBURST);
    ports->ARVALID(signals.ARVALID);
    ports->ARREADY(signals.ARREADY);

    ports->RID(signals.RID);
    ports->RDATA(signals.RDATA);
    ports->RLAST(signals.RLAST);
    ports->RVALID(signals.RVALID);
    ports->RREADY(signals.RREADY);

    ports->AWID(signals.AWID);
    ports->AWADDR(signals.AWADDR);
    ports->AWLEN(signals.AWLEN);
    ports->AWSIZE(signals.AWSIZE);
    ports->AWBURST(signals.AWBURST);
    ports->AWVALID(signals.AWVALID);
    ports->AWREADY(signals.AWREADY);

    ports->WID(signals.WID);
    ports->WDATA(signals.WDATA);
    ports->WLAST(signals.WLAST);
    ports->WVALID(signals.WVALID);
    ports->WREADY(signals.WREADY);

    ports->BID(signals.BID);
    ports->BVALID(signals.BVALID);
    ports->BREADY(signals.BREADY);
}

#endif // AXI_SIGNAL_PORTS_H
