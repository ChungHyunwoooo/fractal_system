/**
 * Lecture 02: AXI Interface Implementation
 *
 * This program demonstrates a simple AXI master-slave system.
 * The master writes data to addresses 0-15 and reads them back.
 *
 * Build:
 *   g++ -std=c++14 -I$SYSTEMC_HOME/include -L$SYSTEMC_HOME/lib-linux64 \
 *       main.cpp -lsystemc -o axi_test
 *
 * Run:
 *   ./axi_test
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
