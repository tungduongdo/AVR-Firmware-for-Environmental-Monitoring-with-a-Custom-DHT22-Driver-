#include <avr/io.h>
#define F_CPU 7372800UL
#include <util/delay.h>
#include "myLCD.h"
#include <stdio.h>
#include <avr/interrupt.h>

#define DHT11_PIN PF0  // Define DHT11 pin as PF0

volatile uint8_t I_RH, D_RH, I_Temp, D_Temp, CheckSum;
// Function to initialize the DHT11 sensor
void DHT11_Request() {
	// Set pin as output
	DDRF |= (1 << DHT11_PIN);
	PORTF &= ~(1 << DHT11_PIN); // Pull pin low
	_delay_ms(20); //* Wait for 20ms
	PORTF |= (1 << DHT11_PIN); // Pull pin high
	//_delay_us(10); // Wait for 30us
	DDRF &= ~(1 << DHT11_PIN); // Set pin as input
}

// Function to get response from DHT11 sensor
void DHT11_Response() {
	DDRF &= ~(1 << DHT11_PIN); // Set pin as input
	while (PINF & (1 << DHT11_PIN)); // Wait for pin to go low
	while (!(PINF & (1 << DHT11_PIN))); // Wait for pin to go high
	while (PINF & (1 << DHT11_PIN)); // Wait for pin to go low
}

// Function to read data from DHT11 sensor
uint8_t DHT11_Read() {
	uint8_t i, result = 0;
	for (i = 0; i < 8; i++) {
		while (!(PINF & (1 << DHT11_PIN))); // Wait for pin to go high
		_delay_us(30); //* Wait for 30us
		if (PINF & (1 << DHT11_PIN)) {
			result |= (1 << (7 - i)); // Read bit and store it
		}
		while (PINF & (1 << DHT11_PIN)); // Wait for pin to go low
	}
	return result;
}

void truyen_uart(unsigned char chr) {
	while (bit_is_clear(UCSR0A, UDRE0));
	UDR0 = chr;
}

volatile unsigned char u_data;
ISR(USART0_RX_vect) {
	u_data = UDR0;
	char buffer[32];

	if (u_data == 'a') 
	{
		sprintf(buffer, "Temp: %d.%dC\r\n", I_Temp, D_Temp);
		for (int i = 0; buffer[i] != '\0'; i++) 
		{
			truyen_uart(buffer[i]);
		}
	} 
	else if (u_data == 'b') 
	{
		sprintf(buffer, "Hum: %d.%d%%\r\n", I_RH, D_RH);
		for (int i = 0; buffer[i] != '\0'; i++) 
		{
			truyen_uart(buffer[i]);
		}
	}
}

int main(void) {
	// Set all PORTE pins as output
	DDRE = 0xFF;
	// Set PE4 high
	PORTE |= (1 << PE4);
	// Set PC0 and PC1 as output
	DDRC |= (1 << PC0) | (1 << PC1);
	UBRR0H = 0;
	UBRR0L = 3;

	UCSR0A = 0x00;
	UCSR0B |= (1 << TXEN0) | (1 << RXEN0) | (1 << RXCIE0);
	UCSR0C |= (1 << UCSZ01) | (1 << UCSZ00);

	sei();
	// Initialize LCD
	init_LCD();

	// Main loop
	while (1) {
		// Start communication with DHT11
		DHT11_Request();
		DHT11_Response();

		// Read data from DHT11
		I_RH = DHT11_Read();  // integral humidity
		D_RH = DHT11_Read();  // decimal humidity
		I_Temp = DHT11_Read();  // integral temperature
		D_Temp = DHT11_Read();  // decimal temperature
		CheckSum = DHT11_Read();  // checksum

		// Check checksum
		if (I_RH + D_RH + I_Temp + D_Temp == CheckSum) {
			// Display on LCD
			clr_LCD();
			move_LCD(1, 1);
			printf_LCD("Temp:");
			putInt_LCD(I_Temp);
			printf_LCD(".");
			putInt_LCD(D_Temp);
			printf_LCD("C");

			move_LCD(2, 1);
			printf_LCD("Hum:");
			putInt_LCD(I_RH);
			printf_LCD(".");
			putInt_LCD(D_RH);
			printf_LCD("%");
		}
		else {
			clr_LCD();
			printf_LCD("Checksum error");
		}

		// Control motor based on temperature
		if (I_Temp >= 29) {
			PORTC |= (1 << PC1); // Set PC1 high (one direction)
			PORTC &= ~(1 << PC0); // Set PC0 low
			PORTE &= ~(1 << PE4); // Turn off indicator LED
			printf_LCD(" ON");
			} 
		else {
			PORTC |= (1 << PC0); // Set PC0 high (other direction)
			PORTC &= ~(1 << PC1); // Set PC1 low
			PORTE |= (1 << PE4); // Turn on indicator LED
			printf_LCD(" OFF");
		}
		_delay_ms(1000); // Delay for 1 second
	}
	return 0;
}