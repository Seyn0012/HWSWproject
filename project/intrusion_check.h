#ifndef INTRUSION_CHECK_H
#define INTRUSION_CHECK_H

// Constants for the alarm system
#define MATRIX_SIZE 9
#define INTRUSION_THRESHOLD 1900

// Declaration of the Top Function that will be synthesized into an IP core
bool IntrusionCheck(int S1, int S2, int C[MATRIX_SIZE][MATRIX_SIZE]);

#endif