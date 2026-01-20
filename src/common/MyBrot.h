#ifndef MYBROT_H
#define MYBROT_H

#include "AXI_slave_if.h"
#include "Memory_map.h"

SC_MODULE(Mybrot){

	public:

	// Ports

	AXI_slave_if* slave_interface_;

    sc_out <bool> interrupt;

	unsigned int register_num_;


	unsigned int slave_read_delay_;

    unsigned int slave_write_delay_;

	

    // Base address

	sc_uint<32> base_address_;


    // Brot hardware register

    sc_uint<32> r_STATE_;

    sc_uint<32> r_INTERRUPT_;

    sc_uint<32> r_INT_ENABLE_;

    sc_uint<32> r_PX_;

    sc_uint<32> r_PY_;

    sc_uint<32> r_DX_;

    sc_uint<32> r_OPSTART_;


	int max_delay_;	//delay

	int each_delay_[32];

	sc_uint<32> col_array_[16]; //result


	sc_event brot_start_;

	

	void RegisterReset(){

		r_STATE_ =1;

	    r_INTERRUPT_ =0;

	    r_INT_ENABLE_ =0;

	    r_PX_ =0;

	    r_PY_ =0;

	    r_DX_ =0;

	    r_OPSTART_ =0;

	}


    void BrotExecution(){

        // Brot reset

	    RegisterReset();

        wait();

        while(1){

            HandlingFSM();

			

        }

    }

    


	typedef enum {

		ST_NONE = 0,

		ST_IDLE = 1,

		ST_EXECUTE = 2,

		ST_INTERRUPT = 3

	}BROT_STATE;


	SC_HAS_PROCESS(Mybrot);

	Mybrot(sc_module_name _name, sc_uint<32> b_addr, unsigned int addr_size){
        (void)_name;  // Unused parameter

		slave_interface_ = new AXI_slave_if("simple_slave_if", b_addr, addr_size);

        slave_read_delay_ =1;

        slave_write_delay_ =1;

        base_address_ =b_addr;

        register_num_ =addr_size >> 2;

		max_delay_ =0;

		base_address_ =b_addr;

		SC_THREAD(BrotExecution);

		sensitive << brot_start_;

        SC_THREAD(SetSlaveData);

        sensitive << slave_interface_->write_reg_event;

        SC_THREAD(GetSlaveData);

        sensitive << slave_interface_->read_reg_event;

	}


	void HandlingFSM() {

		switch (r_STATE_) {

		case ST_IDLE:

			if (r_OPSTART_ != 0) {

#ifdef VERBOSE

				cout << "\nFSM: IDLE -> EXECUTE\n" << endl;

#endif

				max_delay_ =0;

				int px = (int)r_PX_;

				int py = (int)r_PY_;

				for (int i = 0; i < 16; i++) {

					if (r_OPSTART_ & ((sc_uint<32>)1 << i)) {

						each_delay_[i] = 0;

						col_array_[i] = Calc(px >> (COORD_SHIFT - SHIFT), py >> (COORD_SHIFT - SHIFT), i);

						if (max_delay_ < each_delay_[i]){ 

							max_delay_ =each_delay_[i] - 1;

							

						}

						px += (int)r_DX_;

					}

					else {

						break;

					}

				}

				r_STATE_ =ST_EXECUTE;

				r_OPSTART_ =0;

			}

			else {

				wait();

			}

			break;

		case ST_EXECUTE:

			

			if ((max_delay_--) == 0) {

				if (r_INT_ENABLE_ == 1) {

#ifdef VERBOSE

					cout << "\nFSM: EXECUTE -> INTERRUPT\n" << endl;

#endif

					r_STATE_ =ST_INTERRUPT;

					r_INTERRUPT_ =1;

					interrupt.write(1);

				}

				else {

#ifdef VERBOSE

					cout << "\nFSM: EXECUTE -> IDLE\n" << endl;

#endif

					r_STATE_ =ST_IDLE;

					r_INTERRUPT_ =0;

					wait();

				}

			}

			wait(slave_interface_->clk.posedge_event());

			break;

		case ST_INTERRUPT:

			if (r_INTERRUPT_ == 0) {

#ifdef VERBOSE

				cout << "\nFSM: INTERRUPT -> IDLE\n" << endl;

#endif

				interrupt.write(0);

				r_STATE_ =ST_IDLE;								// Move to IDLE state

				wait();

			}

			wait(slave_interface_->clk.posedge_event());

			break;


		default:

			break;

		}


	}

	int Calc(long sx, long sy, int delay_idx) {

		int count = 0;

		long px = sx, py = sy;

		long valueCheck = 4 << SHIFT;


		each_delay_[delay_idx] = 0;



		for (count = 0; count < CONST_VALUE; count++) {

			long px2, py2;


			each_delay_[delay_idx] += 4;//delay


			px2 = (px * px) >> (SHIFT + 1);

			py2 = (py * py) >> (SHIFT + 1);


			// Terminate when (px^2 + py^2) > 2^2.

			if (px2 + py2 > valueCheck) {

				return count;

			}


			py = ((px * py) >> (SHIFT - 1)) + sy;

			px = px2 - py2 + sx;

		}

		return -1;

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

			case BROT_REG_OFFSET_STATE:

				tmp_data = r_STATE_;

				break;

			case BROT_REG_OFFSET_INTERRUPT:

				tmp_data = r_INTERRUPT_;

				break;

			case BROT_REG_OFFSET_INT_ENABLE:

				tmp_data = r_INT_ENABLE_;

				break;

			case BROT_REG_OFFSET_PX:

				tmp_data = r_PX_;

				break;

			case BROT_REG_OFFSET_PY:

				tmp_data = r_PY_;

				break;

			case BROT_REG_OFFSET_DX:

				tmp_data = r_DX_;

				break;

			case BROT_REG_OFFSET_OPSTART:

				tmp_data = r_OPSTART_;

				break;

			default:

				if (offset >= BROT_REG_OFFSET_COL00 && offset <= BROT_REG_OFFSET_COL15)

					tmp_data = (sc_uint<32>) col_array_[(offset - BROT_REG_OFFSET_COL00) >> 2];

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

			case BROT_REG_OFFSET_STATE:

				r_STATE_ =tmp_data;

				break;

			case BROT_REG_OFFSET_INTERRUPT:

				r_INTERRUPT_ =tmp_data;

				break;

			case BROT_REG_OFFSET_INT_ENABLE:

				r_INT_ENABLE_ =tmp_data;

				break;

			case BROT_REG_OFFSET_PX:

				r_PX_ =tmp_data;

				break;

			case BROT_REG_OFFSET_PY:

				r_PY_ =tmp_data;

				break;

			case BROT_REG_OFFSET_DX:

				r_DX_ =tmp_data;

				break;

			case BROT_REG_OFFSET_OPSTART:

				r_OPSTART_ =tmp_data;

				if (r_OPSTART_ == 1) brot_start_.notify();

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

};

#endif // MYBROT_H
