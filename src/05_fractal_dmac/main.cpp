/**
 * Lecture 05: Fractal System with DMAC
 *
 * Software fractal rendering with DMA hardware acceleration.
 * CPU calculates fractals, DMAC handles memory transfers.
 *
 * Components:
 * - CPU (FractalProcessor): Software Mandelbrot calculation
 * - DMAC (MyDMAC): DMA controller for efficient memory transfers
 * - LCD: Display output to BMP file
 * - Memory: Result buffer
 * - AXI Bus: System interconnect
 */

#include "FractalSystemDMAC.h"

int sc_main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    FRACTAL_SYSTEM_DMAC system("fractal_dmac_system");

    sc_start();

    std::cout << "Simulation time: " << sc_time_stamp() << std::endl;
    std::cout << "Simulation End" << std::endl;
    return 0;
}
