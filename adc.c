#include <avr/io.h>

#include "adc.h"


void adc_init(void)
{
    // Initialize the ADC
    /*
        1.) set ADMUXregister REFS1 to a 0 REFS0 to 1
        2.) Set prescale to 128 by turning on ADPS2, ADPS1, ADPS0 bits in ADSCRA register
        3.) Set ADLAR bit to 1 in the ADMUX register
        4.) set ADEN bit to 1
     */
    ADMUX &= ~(1<<REFS1);
    ADMUX |=  (1<<REFS0);
    ADCSRA |= (1<<ADPS2) | (1<<ADPS1) | (1<ADPS0);
    ADMUX |= (1<<ADLAR);
    ADCSRA |= (1 << ADEN);

}

uint8_t adc_sample(uint8_t channel)
{
    // Set ADC input mux bits to 'channel' value

    // Convert an analog input and return the 8-bit result 
    /*
        Copy chanel bits INTO ADMUX
        START a sample
        Wait for ADC to inidcate the sample is ready
        Retrieve and return the sample
    */
    ADMUX = (ADMUX & 0xF8) | (channel & 0x07); // Preserve upper bits and set channel

    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    uint8_t adc_Result = ADCH;
    return adc_Result;

}
