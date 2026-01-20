#ifndef SIMPLE_MEMORY_H
#define SIMPLE_MEMORY_H

#include "AXI_slave_if.h"

SC_MODULE(simple_memory) { // Active as simple memory

    AXI_slave_if* slave_interface_;
    sc_uint<32> base_address_; // Base address

    // Member variable
    sc_uint<8>* memory_;
    unsigned int memory_size_;
    unsigned int slave_read_delay_;
    unsigned int slave_write_delay_;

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

            for (unsigned int j = 0; j < slave_write_delay_ + 1; j++) {
                wait(slave_interface_->clk.posedge_event());
            }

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

                switch (byte) {
                case 0:
                    memory_[offset] = tmp_data.range(7, 0);
                    break;
                case 1:
                    memory_[offset + 0] = tmp_data.range(7, 0);
                    memory_[offset + 1] = tmp_data.range(15, 8);
                    break;
                case 2:
                    memory_[offset + 0] = tmp_data.range(7, 0);
                    memory_[offset + 1] = tmp_data.range(15, 8);
                    memory_[offset + 2] = tmp_data.range(23, 16);
                    memory_[offset + 3] = tmp_data.range(31, 24);
                    break;
                default:
                    break;
                }

                if (offset == (SCRN_WIDTH * SCRN_HEIGHT * 3) - 1) {
                    std::string file_name = sc_time_stamp().to_string();
                    file_name.append("_");
                    file_name.append(this->name());
                    file_name.append(".bmp");

                    ofstream outFile(file_name, std::ios::binary);

                    if (!outFile.is_open()) {
                        cout << sc_time_stamp() << "File is not opend in memory" << endl;
                        sc_stop();
                    }

                    // BMP file header (14 bytes) + DIB header (40 bytes)
                    // 320x200 pixels, 24-bit RGB, no compression
                    outFile
                        << (char)0x42 << (char)0x4D // bfType (BM)
                        << (char)0xB6 << (char)0xBB << (char)0x00 << (char)0x00 // bfSize (file size)
                        << (char)0x00 << (char)0x00 // bfReserved1
                        << (char)0x00 << (char)0x00 // bfReserved2
                        << (char)0x36 << (char)0x00 << (char)0x00 << (char)0x00 // bfOffBits (offset to pixel data)
                        << (char)0x28 << (char)0x00 << (char)0x00 << (char)0x00 // biSize (DIB header size)
                        << (char)0x40 << (char)0x01 << (char)0x00 << (char)0x00 // biWidth (image width in pixels)
                        << (char)0xC8 << (char)0x00 << (char)0x00 << (char)0x00 // biHeight (image height in pixels)
                        << (char)0x01 << (char)0x00 // biPlanes (number of color planes)
                        << (char)0x18 << (char)0x00 // biBitCount (bits per pixel)
                        << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00 // biCompression (compression method)
                        << (char)0x80 << (char)0xBB << (char)0x00 << (char)0x00 // biSizeImage (pixel data size)
                        << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00 // biXPelsPerMeter (horizontal resolution)
                        << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00 // biYPelsPerMeter (vertical resolution)
                        << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00 // biClrUsed (number of colors in palette)
                        << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00; // biClrImportant (important colors)

                    for (int i = memory_size_; i > 0; i--) {
                        outFile << (char)memory_[i - 1];
                    }

                    outFile.close();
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
                if (j == slave_read_delay_) {
                    slave_interface_->read_ready_event.notify();
                }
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

                switch (byte) {
                case 0:
                    tmp_data.range(7, 0) = memory_[offset];
                    break;
                case 1:
                    tmp_data.range(15, 8) = memory_[offset + 1];
                    tmp_data.range(7, 0) = memory_[offset];
                    break;
                case 2:
                    tmp_data.range(31, 24) = memory_[offset + 3];
                    tmp_data.range(23, 16) = memory_[offset + 2];
                    tmp_data.range(15, 8) = memory_[offset + 1];
                    tmp_data.range(7, 0) = memory_[offset];
                    break;
                default:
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

    SC_HAS_PROCESS(simple_memory);

    simple_memory(sc_module_name _name, sc_uint<32> b_addr, unsigned int addr_size) {
        (void)_name;  // Unused parameter

        slave_interface_ = new AXI_slave_if("simple_memory_if", b_addr, addr_size);
        slave_read_delay_ = 40;
        slave_write_delay_ = 40;
        base_address_ = b_addr;
        memory_size_ = addr_size >> 2;
        memory_ = new sc_uint<8>[memory_size_]; // change 32 bit to 4byte

        SC_THREAD(SetSlaveData);
        sensitive << slave_interface_->write_reg_event;

        SC_THREAD(GetSlaveData);
        sensitive << slave_interface_->read_reg_event;
    }
};

#endif // SIMPLE_MEMORY_H
