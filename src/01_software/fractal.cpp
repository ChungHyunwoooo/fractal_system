// The confidential and proprietary information contained in this file may
// only be used by a person authorised under and to the extent permitted
// by a subsisting licensing agreement from ARM Limited.
//
//            (C) COPYRIGHT 2007 ARM Limited.
//                ALL RIGHTS RESERVED
//
// This entire notice must be reproduced on all copies of this file
// and copies of this file may only be made by a person if such person is
// permitted to do so under the terms of a subsisting license agreement
// from ARM Limited.

#include <iostream>
#include <array>
#include <cstdint>
#include <cstdio>

// Screen dimensions
constexpr int SCREEN_WIDTH = 320;
constexpr int SCREEN_HEIGHT = 200;
constexpr int COLOR_CHANNELS = 3;  // RGB
constexpr int ADDR_MODE = 1;

// DMA Controller configuration
constexpr uint32_t DMAC_BASE = 0x10000000;
constexpr uint32_t DMAC_OFF_STATE = 0;
constexpr uint32_t DMAC_OFF_INTERRUPT = 1;
constexpr uint32_t DMAC_OFF_INT_EN = 2;
constexpr uint32_t DMAC_OFF_SRCADDR = 4;
constexpr uint32_t DMAC_OFF_DEST_ADDR = 5;
constexpr uint32_t DMAC_OFF_DATASIZE = 6;
constexpr uint32_t DMAC_OFF_OPSTART = 7;

// Fixed point arithmetic shift
constexpr int SHIFT = 13;
constexpr int COORD_SHIFT = 20;

// Maximum iterations for Mandelbrot calculation
constexpr int MAX_ITERATIONS = 256 / 2;

// Statically allocate memory for screen buffers
constexpr int BUFFER_SIZE = SCREEN_WIDTH * SCREEN_HEIGHT * COLOR_CHANNELS;
std::array<char, BUFFER_SIZE> result_buffer;
std::array<char, BUFFER_SIZE> frame_buffer;

/**
 * Calculate Mandelbrot set iteration count
 *
 * Let p, s represent (px + i*py), (sx + i*sy)
 * Initially:
 *   p = s  =>  (px, py) = (sx, sy)
 *
 * Iterate calculation:
 *   p' = p^2 + s  =>  (px', py') = (px*px - py*py + sx, 2*px*py + sy)
 *
 * All performed using fixed-point arithmetic with precision 'SHIFT'.
 *
 * @param sx X coordinate in fixed-point format
 * @param sy Y coordinate in fixed-point format
 * @return Iteration count, or -1 if max iterations reached
 */
int CalculateMandelbrot(long sx, long sy) {
    long px = sx;
    long py = sy;

    constexpr long threshold = 4 << SHIFT;

    for (int count = 0; count < MAX_ITERATIONS; ++count) {
        const long px2 = (px * px) >> (SHIFT + 1);
        const long py2 = (py * py) >> (SHIFT + 1);

        // Terminate when (px^2 + py^2) > 2^2
        if (px2 + py2 > threshold) {
            return count;
        }

        py = ((px * py) >> (SHIFT - 1)) + sy;
        px = px2 - py2 + sx;
    }

    return -1;
}

/**
 * Render a view of the Mandelbrot set
 *
 * Centered on (cx, cy) with each pixel covering an area of (dx x dy).
 * All values in COORD_SHIFT fixed-point units.
 * Pixels are doubled up horizontally, so the view covers an area of
 * (256*dx, 512*dy).
 *
 * @param cx Center X coordinate
 * @param cy Center Y coordinate
 * @param dx Delta X (width per pixel)
 * @param dy Delta Y (height per pixel)
 */
void Render(int cx, int cy, int dx, int dy) {
    (void)cy;  // Unused parameter
    const int sx = cx - dx * MAX_ITERATIONS;
    const int sy = 0 * dy;
    int py = sy;

    constexpr int y_start = SCREEN_HEIGHT / 2;

    for (int y = y_start - 1; y >= 0; --y) {
        int px = sx;

        for (int x = 0; x < SCREEN_WIDTH; x += 2) {
            const int offset = (y * SCREEN_WIDTH + x) * COLOR_CHANNELS;

            // Get iteration count
            const int col = CalculateMandelbrot(
                px >> (COORD_SHIFT - SHIFT),
                py >> (COORD_SHIFT - SHIFT)
            );

            // Random color mapping
            const unsigned char pixel_r = (col) << 1;
            const unsigned char pixel_g = (col * 9) << 1;
            const unsigned char pixel_b = (col * 7) << 1;

            // Plot first pair of pixels
            result_buffer[offset] = result_buffer[offset + 3] = pixel_r;
            result_buffer[offset + 1] = result_buffer[offset + 4] = pixel_g;
            result_buffer[offset + 2] = result_buffer[offset + 5] = pixel_b;

            // Plot mirror image pixels
            const int mirror_offset = ((SCREEN_HEIGHT - 1 - y) * SCREEN_WIDTH + x) * COLOR_CHANNELS;
            result_buffer[mirror_offset] = result_buffer[mirror_offset + 3] = pixel_r;
            result_buffer[mirror_offset + 1] = result_buffer[mirror_offset + 4] = pixel_g;
            result_buffer[mirror_offset + 2] = result_buffer[mirror_offset + 5] = pixel_b;

            px += dx;
        }

        py -= dy;

        // Progress indicator
        if ((y % 10) == 0) {
            printf("Calculation progress: %d%%\n", (y_start - y) * 100 / y_start);
        }
    }

    printf("Calculation completed.\n");
}

/**
 * Copy result buffer to frame buffer
 */
void CopyResult() {
    for (int y = 0; y < SCREEN_HEIGHT; ++y) {
        for (int x = 0; x < SCREEN_WIDTH; ++x) {
            const int offset = (y * SCREEN_WIDTH + x) * COLOR_CHANNELS;
            frame_buffer[offset] = result_buffer[offset];
            frame_buffer[offset + 1] = result_buffer[offset + 1];
            frame_buffer[offset + 2] = result_buffer[offset + 2];
        }
    }
    printf("Copy completed.\n");
}

/**
 * Zoom in on the Mandelbrot image for several frames
 */
void ZoomLoop() {
    // Center the view on (-1, 0)
    long cx = -(1L << COORD_SHIFT);
    long cy = (0) << COORD_SHIFT;

    // Calculate dx/dy values for initial view 4 units wide and high,
    // given that screen is 256 dx units across and 512 dy units high
    long dx = 4 << (COORD_SHIFT - 8);  // = (4/256) * pow(2, COORD_SHIFT)
    long dy = 4 << (COORD_SHIFT - 9);  // = (4/512) * pow(2, COORD_SHIFT)

    constexpr int NUM_FRAMES = 100;

    for (int count = 0; count < NUM_FRAMES; ++count) {
        Render(cx, cy, dx, dy);
        CopyResult();

        // Zoom in and recenter slightly
        cx -= 2 * dx;
        dx = dx * 16 / 17;
        dy = dy * 16 / 17;
    }
}

int main(int argc, char* argv[]) {
    (void)argc;  // Unused parameter
    (void)argv;  // Unused parameter
    printf("Fractal Display Start!\n");
    ZoomLoop();
    return 0;
}
