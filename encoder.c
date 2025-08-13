#include "encoder.h"
#include "project.h"

void encoder_init(void) {
    // Set PD2 and PD3 as inputs with pull-ups
    DDRD &= ~((1<<PD2)|(1<<PD3));
    PORTD |= ((1<<PD2)|(1<<PD3));
    
    // Enable Pin Change Interrupt for Port D
    PCICR |= (1<<PCIE2);  // Enable PCINT2 interrupt for Port D
    PCMSK2 |= ((1<<PCINT18)|(1<<PCINT19));  // Enable interrupts for PD2 and PD3
    
    // Initialize state variables
    new_state = 0;
    old_state = 0;
    count = 0;
    changed = 0;
}

ISR(PCINT2_vect) {
    uint8_t a = (PIND & (1 << PD2)) >> 2; // Shift down
    uint8_t b = (PIND & (1 << PD3)) >> 3; // Shift down

    // Determine new_state based on a,b
    if      (!b && !a) new_state = 0;
    else if (!b &&  a) new_state = 1;
    else if ( b && !a) new_state = 2;
    else               new_state = 3;

    // If the state changed, figure out the direction
    if (new_state != old_state)
    {
        int direction = 0;
        // Decide direction based on old_state -> new_state transitions
        if      (old_state == 0 && new_state == 1) 
            direction = +1; 
        else if (old_state == 0 && new_state == 2) 
            direction = -1;
        else if (old_state == 1 && new_state == 3) 
            direction = +1;
        else if (old_state == 1 && new_state == 0) 
            direction = -1;
        else if (old_state == 2 && new_state == 3)
            direction = -1;
        else if (old_state == 2 && new_state == 0) 
            direction = +1;
        else if (old_state == 3 && new_state == 1) 
            direction = -1;
        else if (old_state == 3 && new_state == 2) 
            direction = +1;

        // Update old_state
        old_state = new_state;

        // Update the count
        count += direction;

        // Indicate to main() that we've changed
        changed = 1;
    }
} 