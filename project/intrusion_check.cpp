#include "intrusion_check.h"

// Top-level function synthesized into an RTL IP core in Vivado HLS
// Requirement: Max latency must be <= 122 clock cycles
bool IntrusionCheck(int S1, int S2, int C[MATRIX_SIZE][MATRIX_SIZE]) {

    // AXI-Lite interfaces for connecting ports to the Zynq CPU in Vivado
    #pragma HLS INTERFACE s_axilite port=return bundle=CTRL
    #pragma HLS INTERFACE s_axilite port=S1 bundle=CTRL
    #pragma HLS INTERFACE s_axilite port=S2 bundle=CTRL
    #pragma HLS INTERFACE s_axilite port=C bundle=CTRL

    int sum = 0;
    int s_total = S1 + S2; // Pre-compute (S1 + S2) once to save multipliers inside the loop

    // Outer loop over the 9 rows of the camera matrix
    Row_Loop: for (int i = 0; i < MATRIX_SIZE; i++) {
        // Inner loop over the 9 columns of the camera matrix
        Col_Loop: for (int j = 0; j < MATRIX_SIZE; j++) {

            // DESIGN SPACE EXPLORATION (DSE):
            // IP Core 1 (Baseline): Leave these pragmas commented out (or use mild pipelining).
            // IP Core 2 (Optimized): Uncomment one of the pragmas below to reduce latency
            // below 122 clock cycles and compare LUT/FF/DSP usage in your report.

            // #pragma HLS PIPELINE II=1
            // #pragma HLS UNROLL factor=3

            sum += s_total * C[i][j];
        }
    }
    // Compare final sum against threshold (1900)
    // Returns true if intrusion is detected, false otherwise
    return (sum >= INTRUSION_THRESHOLD);
}


