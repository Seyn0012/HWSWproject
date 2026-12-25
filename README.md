# HW/SW Co-design Alarm System (Group 6)

Quick team reminder for how the code is split across Vivado HLS, Vivado hardware integration, and Vivado SDK/Vitis.

## File Split in Vivado HLS
- **Source (`intrusion_check.h`, `intrusion_check.cpp`):** Put these under **Source**. Only `intrusion_check.cpp` is synthesized into the hardware IP core during C Synthesis.
- **Test Bench (`main_tb.cpp`):** Put this under **Test Bench** for C-Simulation and C/RTL Co-Simulation.

## Generating the Two IP Cores (DSE)
1. **IP Core 1 (Baseline):** Synthesize `intrusion_check.cpp` without pragmas (or with basic pipelining) and export it.
2. **IP Core 2 (Optimized):** Uncomment `#pragma HLS PIPELINE` or `#pragma HLS UNROLL`, verify latency stays `<= 122` clock cycles, re-synthesize, and export.

## Moving to Vivado SDK / Vitis
- The state machine logic from `main_tb.cpp` runs on the ARM processor (`main.cpp`).
- Replace the direct `IntrusionCheck(...)` call with AXI read/write calls to the IP core, and read the PIN code from the AXI peripheral.

## Checklist After Exporting to SDK
- **Exact driver names:** Open the generated `xintrusioncheck.h` inside your Board Support Package (`bsp`) folder. Confirm setter, array write (for example `XIntrusioncheck_Set_S1` or `XIntrusioncheck_Write_C_Words`), and return function names match your HLS IP and port names.
- **Response time measurements:** Use `XTime_GetTime(&t_start)` and `XTime_GetTime(&t_end)` to capture ARM clock cycles for each IP core, convert to microseconds using `COUNTS_PER_SECOND`, and add the values to your comparison table.
