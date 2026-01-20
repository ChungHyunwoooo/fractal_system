#ifndef SIMPLE_LCD_H
#define SIMPLE_LCD_H

#include "AXI_slave_if.h"
#include "Memory_map.h"

// Simple LCD module with AXI slave interface
// Receives pixel data via AXI writes and generates BMP output
// Supports 320x200 resolution with 24-bit RGB color
SC_MODULE(simple_LCD) {

public:
    AXI_slave_if* slave_interface_;
    sc_uint<32> base_address_;
    sc_uint<32>* data_buffer_;
    unsigned int LCD_hight_;
    unsigned int LCD_width_;
    unsigned int slave_read_delay_;
    unsigned int slave_write_delay_;
    sc_uint<8>* framebuf_;
    unsigned int framebuf_size_;

    // Simulate framebuffer read access delay
    void FramebufReadDelay() {
#ifdef VERBOSE
        std::cout << std::endl << "===== " << this->name() << " (" << sc_time_stamp() << ")====" << std::endl;
        std::cout << "Slave read delay start! : " << SLAVE_READ_DELAY << " cycles" << std::endl;
#endif
        for (int i = 0; i < SLAVE_READ_DELAY; i++) {
            wait(slave_interface_->clk.posedge_event());
        }
    }

    // Simulate framebuffer write access delay
    void FramebufWriteDelay() {
#ifdef VERBOSE
        std::cout << std::endl << "===== " << this->name() << " (" << sc_time_stamp() << ")====" << std::endl;
        std::cout << "Slave write delay start! : " << SLAVE_READ_DELAY << " cycles" << std::endl;
#endif
        for (int i = 0; i < SLAVE_WRITE_DELAY; i++) {
            wait(slave_interface_->clk.posedge_event());
        }
    }

    // Handle AXI read transactions from master
    // Read framebuffer data and return via AXI interface
    // Pipeline implementation: reads from queue, allowing AR channel independence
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

            for (unsigned int j = 0; j < slave_read_delay_ + 1; j++) {
                if (j == slave_read_delay_) { slave_interface_->read_ready_event.notify(); }
                wait(slave_interface_->clk.posedge_event());
            }

            sc_uint<32> start_addr = trans->addr;
            sc_uint <3> byte = trans->size;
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
                    tmp_data.range(7, 0) = framebuf_[offset];
                    break;
                case 1:
                    tmp_data.range(15, 8) = framebuf_[offset + 1];
                    tmp_data.range(7, 0) = framebuf_[offset];
                    break;
                case 2:
                    tmp_data.range(7, 0) = framebuf_[offset + 0];
                    tmp_data.range(15, 8) = framebuf_[offset + 1];
                    tmp_data.range(23, 16) = framebuf_[offset + 2];
                    tmp_data.range(31, 24) = framebuf_[offset + 3];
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

    // Handle AXI write transactions from master
    // Write pixel data to framebuffer and generate BMP when frame is complete
    // Pipeline implementation: reads from queue, allowing AW channel independence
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
                switch (byte) {
                case 0:
                    framebuf_[offset] = tmp_data.range(7, 0);
                    if ((offset % (320 * 200)) == (320 * 200) - 1) {
                        PrintfFrameBuffer();
                    }
                    break;
                case 1:
                    framebuf_[offset + 0] = tmp_data.range(7, 0);
                    framebuf_[offset + 1] = tmp_data.range(15, 8);
                    if ((offset % (320 * 200)) == (320 * 200) - 2) {
                        PrintfFrameBuffer();
                    }
                    break;
                case 2:
                    framebuf_[offset + 0] = tmp_data.range(7, 0);
                    framebuf_[offset + 1] = tmp_data.range(15, 8);
                    framebuf_[offset + 2] = tmp_data.range(23, 16);
                    framebuf_[offset + 3] = tmp_data.range(31, 24);
                    if ((offset % (320 * 200)) == (320 * 200) - 4) {
                        PrintfFrameBuffer();
                    }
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

    // Generate BMP file from framebuffer
    // Called when a complete frame (320x200) has been written
    void PrintfFrameBuffer() {
        std::string file_name = sc_time_stamp().to_string();
        file_name.append("_simple_LCD.bmp");
        ofstream outFile(file_name, std::ios::binary);

        if (!outFile.is_open()) {
            cout << sc_time_stamp() << "File is not opend in simple_LCD" << endl;
            sc_stop();
        }

        // BMP file header (14 bytes) + DIB header (40 bytes)
        // 320x200 pixels, 24-bit RGB, no compression
        outFile
            << (char)0x42 << (char)0x4D
            << (char)0xB6 << (char)0xBB << (char)0x00 << (char)0x00
            << (char)0x00 << (char)0x00
            << (char)0x00 << (char)0x00
            << (char)0x36 << (char)0x00 << (char)0x00 << (char)0x00
            << (char)0x28 << (char)0x00 << (char)0x00 << (char)0x00
            << (char)0x40 << (char)0x01 << (char)0x00 << (char)0x00
            << (char)0xC8 << (char)0x00 << (char)0x00 << (char)0x00
            << (char)0x01 << (char)0x00
            << (char)0x18 << (char)0x00
            << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00
            << (char)0x80 << (char)0xBB << (char)0x00 << (char)0x00
            << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00
            << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00
            << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00
            << (char)0x00 << (char)0x00 << (char)0x00 << (char)0x00;

        // BMP stores pixels bottom-up, so write in reverse
        for (int i = framebuf_size_ - 1; i >= 0; i--) {
            outFile << (char)framebuf_[i];
        }
        outFile.close();
    }


    SC_HAS_PROCESS(simple_LCD);

    // Constructor: Initialize LCD display with AXI slave interface
    // Creates framebuffer for RGB pixels (3 bytes per pixel)
    simple_LCD(sc_module_name _name, sc_uint<32> b_addr, unsigned int hight, unsigned int width) {
        (void)_name;
        slave_interface_ = new AXI_slave_if("simple_slave_if", b_addr, hight * width * 3);
        slave_read_delay_ = 40;
        slave_write_delay_ = 40;
        base_address_ = b_addr;
        framebuf_size_ = hight * width * 3;
        framebuf_ = new sc_uint<8>[framebuf_size_];
        SC_THREAD(SetSlaveData);
        sensitive << slave_interface_->write_reg_event;
        SC_THREAD(GetSlaveData);
        sensitive << slave_interface_->read_reg_event;
    }

};

#endif // SIMPLE_LCD_H
