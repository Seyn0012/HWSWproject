#include <iostream>

extern "C" {
#include "xil_printf.h"
#include "xparameters.h"        // Hardware base addresses & Device IDs
#include "xintrusioncheck.h"    // Auto-generated driver for your HLS IP core
#include "xintrusioncheck_hw.h" // Auto-generated hardware register definitions
#include "xgpio.h"              // Driver for AXI GPIO (PIN code input)
#include "xtime_l.h"            // Zynq global timer for execution measurements
}

namespace {

constexpr int MATRIX_SIZE = 9;

// Custom LCG pseudo-random generator (matches main_tb.cpp)
unsigned int seed = 42;
int my_rand(int max_val) {
    seed = (1103515245u * seed + 12345u) & 0x7fffffffu;
    return static_cast<int>(seed % static_cast<unsigned int>(max_val + 1));
}

bool valid_pin(int pin) {
    return (pin % 2) == 0; // Even = valid, odd = invalid
}

enum class AlarmState {
    INACTIVE,
    ACTIVE,
    ALARMED
};

} // namespace

int main() {
    XIntrusioncheck ip_core{};
    XGpio pin_gpio{};

    // 1. INITIALIZE THE HLS IP CORE
    // Check xparameters.h for the exact device ID after export
    if (XIntrusioncheck_Initialize(&ip_core, XPAR_INTRUSIONCHECK_0_DEVICE_ID) != XST_SUCCESS) {
        xil_printf("Error: IP core initialization failed!\r\n");
        return XST_FAILURE;
    }

    // 2. INITIALIZE AXI GPIO (FOR READING PIN CODE P)
    if (XGpio_Initialize(&pin_gpio, XPAR_AXI_GPIO_0_DEVICE_ID) != XST_SUCCESS) {
        xil_printf("Error: AXI GPIO initialization failed!\r\n");
        return XST_FAILURE;
    }
    XGpio_SetDataDirection(&pin_gpio, 1, 0xFF); // Channel 1 as input

    // Timing constants (simulated clock in ms, matching main_tb.cpp)
    constexpr int SAMPLE_INTERVAL_MS = 60;
    constexpr int ALARM_TIMEOUT_MS   = 10000;
    constexpr int TIME_STEP_MS       = 10;

    AlarmState state = AlarmState::INACTIVE;
    int sim_time_ms = 0;
    int last_sample_ms = 0;
    int alarm_start_ms = 0;

    int S1 = 0, S2 = 0, P = 0;
    int C[MATRIX_SIZE][MATRIX_SIZE]{};

    XTime t_start = 0, t_end = 0;

    xil_printf("Starting Zynq HW/SW Alarm System \r\n");

    while (true) {
        // STATE 1: INACTIVE
        if (state == AlarmState::INACTIVE) {
            P = static_cast<int>(XGpio_DiscreteRead(&pin_gpio, 1) & 0x0F);

            if (valid_pin(P)) {
                state = AlarmState::ACTIVE;
                last_sample_ms = sim_time_ms;
                xil_printf("[%d ms] INACTIVE -> ACTIVE (PIN %d valid)\r\n", sim_time_ms, P);
            }
        }

        // STATE 2: ACTIVE
        else if (state == AlarmState::ACTIVE) {
            if ((sim_time_ms - last_sample_ms) >= SAMPLE_INTERVAL_MS) {
                last_sample_ms = sim_time_ms;

                // Generate sensor & camera readings
                S1 = my_rand(5);
                S2 = my_rand(5);
                for (int i = 0; i < MATRIX_SIZE; ++i) {
                    for (int j = 0; j < MATRIX_SIZE; ++j) {
                        C[i][j] = my_rand(9);
                    }
                }

                // 3. SEND DATA TO THE HARDWARE IP CORE
                // Verify exact setter/array function names in xintrusioncheck.h
                XIntrusioncheck_Set_S1(&ip_core, static_cast<u32>(S1));
                XIntrusioncheck_Set_S2(&ip_core, static_cast<u32>(S2));
                XIntrusioncheck_Write_C_Words(
                    &ip_core,
                    0,
                    reinterpret_cast<int*>(C),
                    MATRIX_SIZE * MATRIX_SIZE
                );

                // Measure execution and trigger IP core
                XTime_GetTime(&t_start);
                XIntrusioncheck_Start(&ip_core);

                while (!XIntrusioncheck_IsDone(&ip_core)) {
                    // Busy-wait until IP core finishes
                }

                const int intrusion_result = static_cast<int>(XIntrusioncheck_Get_return(&ip_core));
                XTime_GetTime(&t_end);

                if (intrusion_result == 1) {
                    state = AlarmState::ALARMED;
                    alarm_start_ms = sim_time_ms;
                    xil_printf("[%d ms] ACTIVE -> ALARMED (Intrusion! S1=%d, S2=%d)\r\n",
                               sim_time_ms, S1, S2);
                }
            }
        }

        // STATE 3: ALARMED
        else if (state == AlarmState::ALARMED) {
            P = static_cast<int>(XGpio_DiscreteRead(&pin_gpio, 1) & 0x0F);
            const bool pin_ok = valid_pin(P);
            const bool timeout_reached = ((sim_time_ms - alarm_start_ms) >= ALARM_TIMEOUT_MS);

            if (pin_ok || timeout_reached) {
                state = AlarmState::ACTIVE;
                last_sample_ms = sim_time_ms;
                xil_printf("[%d ms] ALARMED -> ACTIVE (%s)\r\n",
                           sim_time_ms, pin_ok ? "Valid PIN" : "10s timeout");
            }
        }

        sim_time_ms += TIME_STEP_MS;
    }

    return 0;
}
