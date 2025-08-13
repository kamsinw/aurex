#include "timers.h"
#include "project.h"

void timer1_init(void) {
    TCCR1A |= (0b11 << WGM10); 
    TCCR1B |= (0b11 << WGM12);
    OCR1A = 156; // 0.01s = 16,000,000 / 1024 * 0.01 = 156.25 counts
    TCCR1B |= (1 << CS12) | (1 << CS10); // Set prescaler to 1024 and start timer
    TIMSK1 |= (1 << OCIE1B) | (1 << TOIE1);
    OCR1B = OCR1A / 2;
}

void timer2_init(void) {
    TCCR2A |= (0b11 << WGM20);  // Fast PWM mode, modulus = 256
    TCCR2A |= (0b10 << COM2A0); // Turn D11 on at 0x00 and off at OCR2A
    OCR2A = 11;        // should start on the left
    TIMSK2 |= (1<<TOIE2);
}

ISR(TIMER1_OVF_vect) {
    // Turn the PWM bit on
    PORTC &= ~(1 << PC3);
}

ISR(TIMER1_COMPB_vect) {
    // Turn the PWM bit off
    PORTC |= (1 << PC3);
}

ISR(TIMER2_OVF_vect) {   
    pwm_counter++;
} 