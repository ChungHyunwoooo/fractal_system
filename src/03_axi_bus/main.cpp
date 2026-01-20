/**
 * Lecture 03: AXI Bus System Implementation
 *
 * This program demonstrates a multi-master AXI system with arbitration.
 * The master writes data to addresses 0-15 and reads them back.
 *
 * Build:
 *   g++ -std=c++14 -I$SYSTEMC_HOME/include -L$SYSTEMC_HOME/lib-linux64 \
 *       main.cpp -lsystemc -o system
 *
 * Run:
 *   ./system
 */

#include "SimpleSystem.h"

int sc_main(int argc, char* argv[]) {
    (void)argc;  // Unused parameter
    (void)argv;  // Unused parameter
    Simple_system system("system");

    sc_start();

    std::cout << "Simulation End" << std::endl;
    return 0;
}
