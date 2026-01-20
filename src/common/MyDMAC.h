#ifndef MYDMAC_H
#define MYDMAC_H

#include "AXI_master_if.h"
#include "AXI_slave_if.h"
#include "Memory_map.h"

// DMAC register constants
#define DMAC_REG_DEFAULT_VALUE_STATE 0x00000001
#define DMAC_REG_DEFAULT_VALUE_INTERRUPT 0x00000000
#define DMAC_REG_DEFAULT_VALUE_INT_ENABLE 0x00000000
#define DMAC_REG_DEFAULT_VALUE_SRC_ADDR 0x00000000
#define DMAC_REG_DEFAULT_VALUE_DST_ADDR 0x00000000
#define DMAC_REG_DEFAULT_VALUE_DATASIZE 0x00000000
#define DMAC_REG_DEFAULT_VALUE_OPSTART 0x00000000
#define DMAC_REG_NUM 0x00000020

SC_MODULE(MyDMAC) {

	// DMAC ports

	AXI_master_if* master_interface_;

	AXI_slave_if* slave_interface_;

	sc_out<bool> interrupt;

	


	// DMAC registers

	sc_uint<32> r_state_;

	sc_uint<32> r_interrupt_;

	sc_uint<32> r_int_enable_;

	sc_uint<32> r_src_addr_;

	sc_uint<32> r_dst_addr_;

	sc_uint<32> r_datasize_;

	sc_uint<32> r_opstart_;


	/// Member variables

	sc_uint<2> master_id_;

	sc_uint<32> base_address_;

	unsigned int slave_read_delay_;

	unsigned int slave_write_delay_;


	sc_uint<32>* data_buffer_; // Master data buffer

	bool is_interrupt_set_; // Flag varible for interrupt

	

	// DMAC event for start simulation process

	sc_event transfer_;



	// constructor

	SC_HAS_PROCESS(MyDMAC);

	MyDMAC(sc_module_name _name, int ID, sc_uint<32> b_addr) {
        (void)_name;  // Unused parameter

		master_id_ = ID;

		base_address_ = b_addr;

		slave_read_delay_ = 1;

		slave_write_delay_ = 1;



		master_interface_ = new AXI_master_if("DMAC_master_if");

		slave_interface_ = new AXI_slave_if("DMAC_slave_if", b_addr, DMAC_REG_NUM);



		SC_THREAD(DmacExecute);

		sensitive << transfer_;

		SC_THREAD(SetSlaveData);

		sensitive << slave_interface_->write_reg_event;

		SC_THREAD(GetSlaveData);

		sensitive << slave_interface_->read_reg_event;

	}

	void RegisterReset() {

		r_state_ = DMAC_REG_DEFAULT_VALUE_STATE;

		r_interrupt_ = DMAC_REG_DEFAULT_VALUE_INTERRUPT;

		r_int_enable_ = DMAC_REG_DEFAULT_VALUE_INT_ENABLE;

		r_src_addr_ = DMAC_REG_DEFAULT_VALUE_SRC_ADDR;

		r_dst_addr_ = DMAC_REG_DEFAULT_VALUE_DST_ADDR;

		r_datasize_ = DMAC_REG_DEFAULT_VALUE_DATASIZE;

		r_opstart_ = DMAC_REG_DEFAULT_VALUE_OPSTART;


		is_interrupt_set_ = false;

	}


	void GetSlaveData() {

		wait();

		while (1) {

			// Check if queue has pending transactions
			if (slave_interface_->readQueue.empty()) {
				// No transactions in queue - wait for next
				wait(slave_interface_->queue_not_empty_read);
				continue;
			}

			// Get transaction from queue (FIFO order)
			AXITransaction* trans = slave_interface_->readQueue.front();
			slave_interface_->readQueue.pop();

			// Slave read delay

			for (unsigned int j = 0; j < slave_read_delay_ + 1; j++) {

				if (j == slave_read_delay_) { slave_interface_->read_ready_event.notify(); }

				wait(slave_interface_->clk.posedge_event());

			}


			sc_uint<32> start_addr = trans->addr;

			sc_uint <3> byte = trans->size; // simple slave un-support byte size

			sc_uint <2> type = trans->type;

			sc_uint <4> len = trans->len;

			sc_uint<32> addr = start_addr;

			slave_interface_->Rlen = len;

			slave_interface_->Rid = trans->ID;


			sc_uint<32> tmp_data;

			for (unsigned int i = 0; i < len + 1; i++) {

				sc_uint<32> offset = addr - base_address_;

				switch (offset) {

				case DMAC_OFF_STATE:

					tmp_data = r_state_;

					break;

				case DMAC_OFF_INTERRUPT:

					tmp_data = r_interrupt_;

					break;

				case DMAC_OFF_INT_ENABLE:

					tmp_data = r_int_enable_;

					break;

				case DMAC_OFF_SRC_ADDR:

					tmp_data = r_src_addr_;

					break;

				case DMAC_OFF_DST_ADDR:

					tmp_data = r_dst_addr_;

					break;

				case DMAC_OFF_DATASIZE:

					tmp_data = r_datasize_;

					break;

				case DMAC_OFF_OPSTART:

					tmp_data = r_opstart_;

					break;

				default:

					tmp_data = 0xBEFFBEFF;

					break;

				}

				addr = slave_interface_->burst_addr_change(addr, start_addr, byte, type, len);

				slave_interface_->read_buffer = tmp_data;

				slave_interface_->set_read_data_event.notify();

				wait(slave_interface_->get_read_data_event);

			}

			// Transaction complete - free memory
			delete trans;
			wait();

		}

	}


	void SetSlaveData() {

		wait();

		while (1) {

			// Check if queue has pending transactions
			if (slave_interface_->writeQueue.empty()) {
				// No transactions in queue - wait for next
				wait(slave_interface_->queue_not_empty_write);
				continue;
			}

			// Get transaction from queue (FIFO order)
			AXITransaction* trans = slave_interface_->writeQueue.front();
			slave_interface_->writeQueue.pop();

			for (unsigned int j = 0; j < slave_write_delay_ + 1; j++) { wait(slave_interface_->clk.posedge_event()); }


			sc_uint<32> start_addr = trans->addr;

			sc_uint <3> byte = trans->size;

			sc_uint <2> type = trans->type;

			sc_uint <4> len = trans->len;

			sc_uint<32> addr = start_addr;

			slave_interface_->Wid = trans->ID;

			slave_interface_->Wlen = len;

			slave_interface_->write_ready_event.notify();

			for (unsigned int i = 0; i < len + 1; i++) {

				wait(slave_interface_->set_write_data_event);

				sc_uint<32> offset = addr - base_address_;

				sc_uint<32> tmp_data = slave_interface_->write_buffer;

				switch (offset) {

				case DMAC_OFF_STATE:

					r_state_ = tmp_data;

					break;

				case DMAC_OFF_INTERRUPT:

					r_interrupt_ = tmp_data;

					break;

				case DMAC_OFF_INT_ENABLE:

					r_int_enable_ = tmp_data;

					break;

				case DMAC_OFF_SRC_ADDR:

					r_src_addr_ = tmp_data;

					break;

				case DMAC_OFF_DST_ADDR:

					r_dst_addr_ = tmp_data;

					break;

				case DMAC_OFF_DATASIZE:

					r_datasize_ = tmp_data;

					break;

				case DMAC_OFF_OPSTART:

					r_opstart_ = tmp_data;

					transfer_.notify();

					break;

				default:

					break;

				}

				addr = slave_interface_->burst_addr_change(addr, start_addr, byte, type, len);

				slave_interface_->write_resp_event.notify();

			}

			// Transaction complete - free memory
			delete trans;
			wait();

		}

		return;

	}


	void DmacExecute() {

		//reset

		RegisterReset();

		wait();

		while (1) {

			HandlingFSM();

		}

	}


	void HandlingFSM() {

		switch (r_state_) {

		case ST_IDLE:

			if (r_opstart_ == 1) {

				r_state_ = ST_TRANSFER;		// Move to TRANSFER state

				r_opstart_ = 0;					// Clear OPSTART

			}

			else {

				wait();

			}

			break;


		case ST_TRANSFER:

			while (1) {

				sc_uint<4> burstLength;

				if (r_datasize_ > 64) {

					r_datasize_ = r_datasize_ - 64;

					burstLength = BURST_LEN_16;

					data_buffer_ = master_interface_->master_read(master_id_, r_src_addr_, DATA_SIZE_4BYTE, BURST_INCR, burstLength);

					master_interface_->master_write(master_id_, r_dst_addr_, data_buffer_, DATA_SIZE_4BYTE, BURST_INCR, burstLength);

				}

				else {

					r_datasize_ = 0;

					burstLength = (r_datasize_ >> 2) - 1;

					data_buffer_ = master_interface_->master_read(master_id_, r_src_addr_, DATA_SIZE_4BYTE, BURST_INCR, burstLength);

					master_interface_->master_write(master_id_, r_dst_addr_, data_buffer_, DATA_SIZE_4BYTE, BURST_INCR, burstLength);

					break;

				}

				r_src_addr_ = r_src_addr_ + 64;

				r_dst_addr_ = r_dst_addr_ + 64;

			}

			if (r_int_enable_ == 0) {

				r_state_ = ST_IDLE;

				wait();

			}

			else {

				r_state_ = ST_INTERRUPT;

				r_interrupt_ = 1;

				is_interrupt_set_ = false;

			}

			break;


		case ST_INTERRUPT:


			if (r_interrupt_ == 0x0) {

				interrupt.write(0);

				r_state_ = ST_IDLE;								// Move to IDLE state

				is_interrupt_set_ = false;								// Clear isInterruptSet flag

				wait();

			}

			else {

				if (!is_interrupt_set_) {

					is_interrupt_set_ = true;							// Set isInterruptSet flag

					interrupt.write(1);

				}

			}

			wait(slave_interface_->clk.posedge_event());

			break;

		default:

			break;

		}

	}


	typedef enum {

		ST_NONE = 0,

		ST_IDLE = 1,

		ST_TRANSFER = 2,

		ST_INTERRUPT = 4,

	}DMAC_STATE;

};

#endif // MYDMAC_H
