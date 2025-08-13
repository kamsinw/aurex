#include "serial.h"
#include "project.h"

// Global variables for serial communication
volatile char rx_buffer[5];  // Buffer for received data
volatile uint8_t rx_count = 0;   // Count of received characters
volatile uint8_t data_started = 0;  // Flag for start of data
volatile uint8_t data_valid = 0;    // Flag for valid data
volatile uint8_t using_remote = 0;  // Flag for using remote settings
volatile uint8_t send_button_pressed = 0;  // Flag for SEND button
volatile uint8_t remote_button_pressed = 0;  // Flag for LOCAL/REMOTE button
volatile uint8_t remote_temp_low = 0;  // Store remote low threshold
volatile uint8_t remote_temp_high = 0; // Store remote high threshold

void serial_init(void) {
    // Set baud rate to 9600
    UBRR0 = 103;  // 16000000/(16*9600) - 1 = 103.166
    
    // Enable transmitter and receiver
    UCSR0B = (1<<TXEN0) | (1<<RXEN0) | (1<<RXCIE0);
    
    // Set frame format: 8 data bits, no parity, 1 stop bit
    UCSR0C = (1<<UCSZ01) | (1<<UCSZ00);
    
    // Initialize tri-state buffer control pin (PB4)
    DDRB |= (1<<PB4);  // Set PB4 as output
    PORTB |= (1<<PB4); // Set PB4 high to disable buffer during initialization
    
    // Enable Pin Change Interrupt for Port C
    PCICR |= (1<<PCIE1);  // Enable PCINT1 interrupt
    PCMSK1 |= (1<<PCINT8) | (1<<PCINT13);  // Enable interrupts for PC0 and PC5
    
    // Now enable the tri-state buffer by setting PB4 low
    PORTB &= ~(1<<PB4);
}

void send_thresholds(uint8_t low, uint8_t high) {
    // Send start character
    while ((UCSR0A & (1<<UDRE0)) == 0) { }
    UDR0 = '<';
    _delay_ms(1);  // Add small delay between characters
    
    // Send low threshold (2 digits)
    while ((UCSR0A & (1<<UDRE0)) == 0) { }
    UDR0 = (low/10) + '0';
    _delay_ms(1);
    while ((UCSR0A & (1<<UDRE0)) == 0) { }
    UDR0 = (low%10) + '0';
    _delay_ms(1);
    
    // Send high threshold (2 digits)
    while ((UCSR0A & (1<<UDRE0)) == 0) { }
    UDR0 = (high/10) + '0';
    _delay_ms(1);
    while ((UCSR0A & (1<<UDRE0)) == 0) { }
    UDR0 = (high%10) + '0';
    _delay_ms(1);
    
    // Send end character
    while ((UCSR0A & (1<<UDRE0)) == 0) { }
    UDR0 = '>';
    
    // Display sent thresholds on second line
    // lcd_moveto(1, 0);
    // lcd_stringout("Sent: ");
    // char buf[10];
    // snprintf(buf, 10, "L:%2d H:%2d", low, high);
    // lcd_stringout(buf);
}

void process_received_data(void) {
    if (data_valid) {
        // — parse ASCII digits into two numbers — 
        char tmp[5];
        for (int i = 0; i < rx_count; i++)
            tmp[i] = rx_buffer[i];
        tmp[rx_count] = '\0';

        remote_temp_low  = (tmp[0]-'0')*10 + (tmp[1]-'0');
        remote_temp_high = (tmp[2]-'0')*10 + (tmp[3]-'0');

        // — display on line 2 —
        lcd_moveto(1, 0);
        lcd_stringout("Rcv: ");
        char buf[10];
        snprintf(buf, sizeof(buf), "L:%02d H:%02d",
                 remote_temp_low, remote_temp_high);
        lcd_stringout(buf);

        // — now handle any PC5‐press (toggle) that happened earlier —
        if (remote_button_pressed) {
            debounce2(PC5);
            remote_button_pressed = 0;
            using_remote = !using_remote;
            if (using_remote) {
                lcd_moveto(1, 15); lcd_stringout("<");
                lcd_moveto(0, 0); lcd_stringout(" ");
            } else {
                lcd_moveto(0, 0); lcd_stringout(">");
                lcd_moveto(1, 15); lcd_stringout(" ");
            }
        }
        // leave data_valid = 1 so you can still re‐display until new data arrives
    }

    // 2) SEND‐button handling
    if (send_button_pressed) {
        send_button_pressed = 0;
        send_thresholds(temp_low, temp_high);
    }
}

ISR(USART_RX_vect) {
    char received = UDR0;
    
    if (received == '<') {
        // Start of new transmission
        data_started = 1;
        rx_count = 0;
        data_valid = 0;  // Clear valid flag at start of new transmission
    }
    else if (data_started) {
        if (received == '>') {
            // End of transmission
            if (rx_count == 4) {  // We expect exactly 4 digits (2 for low, 2 for high)
                rx_buffer[rx_count] = '\0';  // Null terminate
                data_valid = 1;  // Set valid flag only if we have correct number of digits
            }
            data_started = 0;
        }
        else if (received >= '0' && received <= '9' && rx_count < 4) {
            // Valid digit - store in buffer
            rx_buffer[rx_count] = received;
            rx_count++;
        }
        else {
            // Invalid character or buffer overflow
            data_started = 0;
            data_valid = 0;
            rx_count = 0;
        }
    }
}

ISR(PCINT1_vect) {
    // Check if SEND button (PC0) is pressed
    if ((PINC & (1<<PC0)) == 0) {
        send_button_pressed = 1;
    }
    
    // Check if LOCAL/REMOTE button (PC5) is pressed
    if ((PINC & (1<<PC5)) == 0) {
        remote_button_pressed = 1;
       
    }
} 
void debounce2(uint8_t bit)
{
    // Add code to debounce input "bit" of PINC
    // assuming we have sensed the start of a press.

    _delay_ms(10);
    while((PINC &(1<<bit)) == 0){}
    _delay_ms(10);
}