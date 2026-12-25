#include <iostream>
#include "intrusion_check.h"

// Custom Pseudo-Random Generator (LCG)
// Needed because standard C++ rand() is not synthesizable in HLS
static unsigned int seed = 42;
int my_rand(int max_val) {
    seed = (1103515245 * seed + 12345) & 0x7fffffff;
    return seed % (max_val + 1);
}

// PIN Code Validation Function
// Returns true if P is even (valid), false if P is odd (invalid)
bool valid_pin(int P) {
    return (P % 2) == 0;
}

// Golden reference calculation to verify HLS output (SW == HW)
bool ref_intrusion_check(int S1, int S2, int C[MATRIX_SIZE][MATRIX_SIZE]) {
    int expected_sum = 0;
    for (int i = 0; i < MATRIX_SIZE; i++) {
        for (int j = 0; j < MATRIX_SIZE; j++) {
            expected_sum += (S1 + S2) * C[i][j];
        }
    }
    return (expected_sum >= INTRUSION_THRESHOLD);
}

// Overall Alarm System states
enum AlarmState {
    INACTIVE,
    ACTIVE,
    ALARMED
};

int main() {
    // Timing constants (using simulated time in milliseconds)
    const int SAMPLE_INTERVAL_MS = 60;     // Sensors & camera sample every 60 ms
    const int ALARM_TIMEOUT_MS   = 10000;  // 10 second timeout in ALARMED state
    const int MAX_SIM_TIME_MS    = 25000;  // Stop simulation after 25 seconds
    const int TIME_STEP_MS       = 10;     // Advance simulated clock by 10 ms per loop

    AlarmState state = INACTIVE;
    int sim_time_ms = 0;
    int last_sample_ms = 0;
    int alarm_start_ms = 0;

    int S1 = 0, S2 = 0, P = 0;
    int C[MATRIX_SIZE][MATRIX_SIZE];
    int errors = 0;

    std::cout << "--- Starting Alarm System Simulation ---\n";

    while (sim_time_ms <= MAX_SIM_TIME_MS) {
        if (state == INACTIVE) {
            P = my_rand(9); // Generate random PIN between 0 and 9
            if (valid_pin(P)) {
                state = ACTIVE;
                last_sample_ms = sim_time_ms;
                std::cout << "[" << sim_time_ms << " ms] INACTIVE -> ACTIVE (Valid PIN: " << P << ")\n";
            }
        }
        else if (state == ACTIVE) {
            // Only sample sensors and camera every 60 ms
            if ((sim_time_ms - last_sample_ms) >= SAMPLE_INTERVAL_MS) {
                last_sample_ms = sim_time_ms;

                // Sensor readings v(S1), v(S2) in [0, 5]
                S1 = my_rand(5);
                S2 = my_rand(5);

                // Camera reading: 9x9 matrix with values in [0, 9]
                for (int i = 0; i < MATRIX_SIZE; i++) {
                    for (int j = 0; j < MATRIX_SIZE; j++) {
                        C[i][j] = my_rand(9);
                    }
                }

                // Call the hardware IP core function (IntrusionCheck) and verify against reference
                bool intrusion = IntrusionCheck(S1, S2, C);
                bool expected  = ref_intrusion_check(S1, S2, C);

                if (intrusion != expected) {
                    std::cout << "[" << sim_time_ms << " ms] ERROR: Mismatch! Expected "
                              << expected << ", got " << intrusion << "\n";
                    errors++;
                }

                if (intrusion) {
                    state = ALARMED;
                    alarm_start_ms = sim_time_ms;
                    std::cout << "[" << sim_time_ms << " ms] ACTIVE -> ALARMED "
                              << "(Intrusion detected! S1=" << S1 << ", S2=" << S2 << ". Sampling stopped.)\n";
                }
            }
        }
        else if (state == ALARMED) {
            // Sampling is stopped here. Wait for valid PIN or 10s timeout.
            P = my_rand(9);
            bool pin_ok = valid_pin(P);
            bool timeout_reached = ((sim_time_ms - alarm_start_ms) >= ALARM_TIMEOUT_MS);

            if (pin_ok || timeout_reached) {
                state = ACTIVE;
                last_sample_ms = sim_time_ms;
                std::cout << "[" << sim_time_ms << " ms] ALARMED -> ACTIVE ("
                          << (pin_ok ? "Valid PIN entered" : "10s timeout expired") << ")\n";
            }
        }

        // Advance simulated time
        sim_time_ms += TIME_STEP_MS;
    }

    if (errors == 0) {
        std::cout << "--- Simulation Passed (0 errors) ---\n";
        return 0; // Return 0 tells Vivado HLS C-Simulation that the test passed
    } else {
        std::cout << "--- Simulation Failed (" << errors << " errors) ---\n";
        return 1;
    }
}