#ifndef SERIAL_H
#define SERIAL_H

#include <avr/io.h>
#include <stdio.h>

// Global variables for serial communication
extern volatile char rx_buffer[5];  // Buffer for received data
extern volatile uint8_t rx_count;   // Count of received characters
extern volatile uint8_t data_started;  // Flag for start of data
extern volatile uint8_t data_valid;    // Flag for valid data
extern volatile uint8_t using_remote;  // Flag for using remote settings
extern volatile  uint8_t remote_temp_low;  // Store remote low threshold
extern volatile uint8_t remote_temp_high;  // Store remote low threshold

// Function declarations
void serial_init(void);
void send_thresholds(uint8_t low, uint8_t high);
void process_received_data(void);
void enable_tri_state_buffer(void);

#endif // SERIAL_H 