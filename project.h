#ifndef PROJECT_H
#define PROJECT_H

#include <avr/io.h>
#include <util/delay.h>
#include <stdlib.h>
#include <stdio.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include "lcd.h"
#include "ds18b20.h"
#include "encoder.h"
#include "timers.h"
#include "serial.h"

// EEPROM addresses for thresholds
#define EEPROM_LOW_ADDR  1
#define EEPROM_HIGH_ADDR 2

// Global variables
extern volatile int temp_low;
extern volatile int temp_high;
extern volatile int flag;
extern volatile int new_state, old_state;
extern volatile int changed;
extern volatile int count;
extern volatile int pwm_counter;

// Function declarations
void debounce(uint8_t bit);
void lcd_init(void);
void lcd_moveto(unsigned char r, unsigned char c);
void lcd_stringout(char *str);
void lcd_writecommand(unsigned char x);
void lcd_writedata(unsigned char x);

// DS18B20 functions - using declarations from ds18b20.h
// These are already declared in ds18b20.h, so we don't need to redeclare them here

// Timer functions
void timer1_init(void);
void timer2_init(void);

// Encoder functions
void encoder_init(void);

// Serial functions
void serial_init(void);
void enable_tri_state_buffer(void);
void send_thresholds(uint8_t low, uint8_t high);
void process_received_data(void);

#endif 