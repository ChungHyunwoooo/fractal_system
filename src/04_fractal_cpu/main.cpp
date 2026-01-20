/**
 * Lecture 04: CPU-Only Fractal System
 *
 * Pure software fractal rendering using SystemC.
 * No hardware accelerators - CPU does all calculations.
 *
 * Components:
 * - CPU (FractalProcessor): Software Mandelbrot calculation
 * - LCD: Display output to BMP file
 * - Memory: Result buffer
 * - AXI Bus: System interconnect
 */

#include "FractalSystemCPU.h"

int sc_main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    FRACTAL_SYSTEM_CPU system("fractal_cpu_system");

    sc_start();

    std::cout << "Simulation time: " << sc_time_stamp() << std::endl;
    std::cout << "Simulation End" << std::endl;
    return 0;
}
