/**
 * Lecture 04: Hardware-Accelerated Fractal Rendering
 *
 * This program demonstrates a complete SoC with:
 * - CPU master (fractal_processor)
 * - Fractal hardware accelerator (Mybrot)
 * - DMA controller (MyDMAC)
 * - Memory hierarchy
 * - LCD display
 *
 * Build:
 *   g++ -std=c++14 -I$SYSTEMC_HOME/include -L$SYSTEMC_HOME/lib-linux64 \
 *       main.cpp -lsystemc -o fractal_hw
 *
 * Run:
 *   ./fractal_hw
 */

#include "FractalSystem.h"

int sc_main(int argc, char* argv[]) {
    (void)argc;  // Unused parameter
    (void)argv;  // Unused parameter
    SYSTEM system("fractal_system");

    sc_start();

    std::cout << "Simulation time: " << sc_time_stamp() << std::endl;
    std::cout << "Simulation End" << std::endl;
    return 0;
}
