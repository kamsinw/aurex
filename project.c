#include "project.h"

// Global variables
volatile int flag = 0;
volatile int new_state, old_state;
volatile int changed = 0;  // Flag  state change
volatile int temp_low = 50;  // Initialize with default value
volatile int temp_high = 90; // Initialize with default value
volatile int count = 0;    // count for the temperature
volatile int pwm_counter = 0;
volatile int temp_f = 0;   // Current temperature value
volatile int used_temp_low=0, used_temp_high = 0;

// EEPROM addresses for thresholds
#define EEPROM_LOW_ADDR  1
#define EEPROM_HIGH_ADDR 2

int main(void)
{
    //Temperature variables
    unsigned char t[2];
    int16_t raw;     // Raw temperature reading
    int32_t c100;    // Temperature in Celsius * 100
    int32_t f10;     // Temperature in Fahrenheit * 10

    //sevor green flag
    int was_green = 0;

    //States
    enum state { HIGH, LOW };

    //Pull up for Temperature button
    PORTB |= (1<<PB5);
    
    PCICR |= (1 << PCIE0); 
    PCMSK0 |= (1 << PCINT5); 


    PORTC |= (1<<PC5);

    //r LEDS
    DDRC |= ((1<<PC2)|(1<<PC3)|(1<<PC4));

    // the servo motor
    DDRB |= (1<<PB3);

    //button temperature state
    uint8_t state = LOW;

    // Initialize the LCD
    lcd_init();

    // Initialize the led green interupt
    timer1_init();

    // Initialize the servo motor pwm
    timer2_init();
    
    // Initialize the rotary encoder
    encoder_init();
    
    // Initialize serial communication
    serial_init();
    
    // Enable interrupts
    sei();
    
    //splash screen
    lcd_writecommand(1);
    lcd_moveto(0,3);
    lcd_stringout("Kamsi Nwabueze");
    lcd_moveto(1,2);
    lcd_stringout("EE109 PROJECT");
    _delay_ms(1000);
    lcd_writecommand(1);

    // Load thresholds from EEPROM with validation
    int8_t lo = eeprom_read_byte((void*)EEPROM_LOW_ADDR);
    int8_t hi = eeprom_read_byte((void*)EEPROM_HIGH_ADDR);
    
    // Validate and set thresholds
    if (lo >= 50 && lo <= 90) {
        temp_low = lo;
    } else {
        temp_low = 50;  // Default if invalid
        eeprom_update_byte((void*)EEPROM_LOW_ADDR, temp_low);
    }
    
    if (hi >= 50 && hi <= 90 && hi >= temp_low) {
        temp_high = hi;
    } else {
        temp_high = 90;  // Default if invalid
        eeprom_update_byte((void*)EEPROM_HIGH_ADDR, temp_high);
    }

    if (ds_init() == 0) {    // Initialize 
        // Sensor not responding
        lcd_stringout("fail");
    }
    
    ds_convert();    // Start first temperature conversion

    while (1) {
        if (ds_temp(t)) {    // True if conversion complete
            // Convert temperature using new method
            raw = (t[1]<<8)|t[0];
            c100 = ((int32_t)raw*100)/16;
            f10 = (c100*9/5+3200)/10;
            temp_f = (int16_t)f10;
            
            // Display temperature
            char buf[10];
            snprintf(buf, 10, "%2d.%1d", temp_f/10, temp_f%10);
            lcd_moveto(0,12);
            lcd_stringout(buf);
            
            ds_convert();   // Start next conversion
        }
        
        //the state of the button for temperature
        if(flag == 1){
            if(state == LOW){
                state = HIGH;
                debounce(PB5);
            }else if(state == HIGH){
                state = LOW;
                debounce(PB5);
            }
            flag = 0;
        }

        //what the change of state for button temperature does
        if(state == LOW){
            lcd_moveto(0,5);
            lcd_stringout(" ");
            lcd_moveto(0,0);
            lcd_stringout(">");

        }else if(state == HIGH){
            lcd_moveto(0,0);
            lcd_stringout(" ");
            lcd_moveto(0,5);
            lcd_stringout(">");

        }
        
        //Updates the low and high thresholds when rotating the rotary
        if(changed) {
            changed = 0;
            
            if(state == LOW) {
                temp_low += count;
                if(temp_low < 50){
                    temp_low = 50;
                }
                if(temp_low > temp_high) {
                    temp_low = temp_high;
                }
            } else if(state == HIGH) {
                temp_high += count;
                if(temp_high < temp_low) {
                    temp_high = temp_low;
                }
                if(temp_high > 90) {
                    temp_high = 90;
                }
            }
            
            count = 0;  
        }

        //Reads out the low and high thresholds to the lcd
        lcd_moveto(0,1);
        char low[10];
        snprintf(low, 10, "L:%2d", temp_low);
        lcd_stringout(low);
        lcd_moveto(0,6);
        char high[10];
        snprintf(high, 10, "H:%2d", temp_high);
        lcd_stringout(high);
        
        //saves the values of low and high in the eeprom
        eeprom_update_byte((void *) EEPROM_LOW_ADDR, temp_low);
        eeprom_update_byte((void *) EEPROM_HIGH_ADDR, temp_high);
        //if remote or not
        //if remote, then used varbiles equale to temp low and temp high
        //else remote false then used varibles equalr to remote low and remote high
        if(using_remote)
        {
            used_temp_high= remote_temp_high;
            used_temp_low=remote_temp_low;
        }
        else{
            used_temp_high=temp_high;
            used_temp_low=temp_low;
        }

        //Logic for LEDs
        if(temp_f/10 > used_temp_high){
            if(was_green == 1)
            {
                pwm_counter=0;
                was_green=0;
            }
            PORTC |= (1<<PC2);
            OCR1B = 0;
            PORTC &= ~(1<<PC4);
            TCCR2B |= (0b111 << CS20);  // Prescaler = 1024, 16ms
        }else if(temp_f/10 < used_temp_low){
            if(was_green==1){
                pwm_counter=0;
                was_green=0;
            }
            PORTC |= (1<<PC4);
            OCR1B = 0;
            PORTC &= ~(1<<PC2);
            TCCR2B |= (0b111 << CS20);  // Prescaler = 1024, 16ms
        }else if((used_temp_low == used_temp_high) && (temp_f/10 == used_temp_high)){
            PORTC |= (1<<PC4)|(1<<PC2);
            OCR1B = (3*OCR1A)/4;
            TCCR2B &= 0xF8;// Turn timer off
            was_green = 1;
        }else{
            PORTC |= (1<<PC4)|(1<<PC2);
            OCR1B = ((temp_f/10 - used_temp_low) * (OCR1A / 2)) / (used_temp_high - used_temp_low);
            TCCR2B &= 0xF8;// Turn timer off
            was_green = 1;
        }
        OCR2A = 11 + (pwm_counter/25);
        
        // Process serial communication
        process_received_data();
    }   
}

ISR(PCINT0_vect)
{
    if(!(PINB & (1<<PB5))){
        flag = 1;
    }
}

void debounce(uint8_t bit)
{
    // Add code to debounce input "bit" of PINC
    // assuming we have sensed the start of a press.

    _delay_ms(10);
    while((PINB &(1<<bit)) == 0){}
    _delay_ms(10);
}