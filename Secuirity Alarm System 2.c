// CONFIGURATION BITS (adjust for your oscillator)
#pragma config FOSC = HS        // High-speed crystal/resonator (4-20MHz)
#pragma config WDTE = OFF       // Watchdog disabled
#pragma config PWRTE = OFF      // Power-up timer disabled
#pragma config BOREN = OFF      // Brown-out reset disabled
#pragma config LVP = OFF        // Low-voltage programming off
#pragma config CPD = OFF        // Data memory code protection off
#pragma config CP = OFF         // Flash code protection off

#include <xc.h>
#include <stdint.h>
#include <string.h>

#define _XTAL_FREQ 20000000      // CHANGE to match your crystal (e.g., 4000000 for 4MHz)

// Pin definitions
#define PIR     RB2
#define REED    RB3
#define FLAME   RB4

#define GREEN_LED   RC0
#define RED_LED     RC1
#define ORANGE_LED  RC2

// LCD control pins
#define LCD_RS  RD0
#define LCD_EN  RD2
#define LCD_D4  RD4
#define LCD_D5  RD5
#define LCD_D6  RD6
#define LCD_D7  RD7

// LCD functions
void Lcd_PulseEnable(void) {
    LCD_EN = 1;
    __delay_us(1);
    LCD_EN = 0;
    __delay_us(100);
}

void Lcd_SendNibble(uint8_t nibble) {
    LCD_D4 = (nibble >> 0) & 1;
    LCD_D5 = (nibble >> 1) & 1;
    LCD_D6 = (nibble >> 2) & 1;
    LCD_D7 = (nibble >> 3) & 1;
    Lcd_PulseEnable();
}

void Lcd_SendByte(uint8_t data, uint8_t isCommand) {
    LCD_RS = isCommand ? 0 : 1;   // 0 = command, 1 = data
    Lcd_SendNibble(data >> 4);     // high nibble
    Lcd_SendNibble(data & 0x0F);   // low nibble
    if (!isCommand && data == '\n') __delay_ms(2);
    else __delay_us(100);
}

void Lcd_Clear(void) {
    Lcd_SendByte(0x01, 1);   // clear display
    __delay_ms(2);
}

void Lcd_SetCursor(uint8_t row, uint8_t col) {
    uint8_t address = (row == 0) ? 0x80 : 0xC0;  // row0: 0x80, row1: 0xC0
    Lcd_SendByte(address + col, 1);
}

void Lcd_Print(const char *str) {
    while (*str) Lcd_SendByte(*str++, 0);
}

void Lcd_Init(void) {
    __delay_ms(50);           // power-up delay
    // 4-bit initialisation sequence
    LCD_RS = 0;
    Lcd_SendNibble(0x03);
    __delay_ms(5);
    Lcd_SendNibble(0x03);
    __delay_us(150);
    Lcd_SendNibble(0x03);
    __delay_us(150);
    Lcd_SendNibble(0x02);     // switch to 4-bit mode
    __delay_us(150);
    
    Lcd_SendByte(0x28, 1);    // 2 lines, 5x7 dots
    Lcd_SendByte(0x0C, 1);    // display on, cursor off
    Lcd_SendByte(0x06, 1);    // entry mode: increment, no shift
    Lcd_Clear();
}

void main(void) {
    // Port directions
    TRISB2 = 1; TRISB3 = 1; TRISB4 = 1;   // PIR, Reed, Flame as inputs
    TRISC0 = 0; TRISC1 = 0; TRISC2 = 0;   // LEDs as outputs
    TRISD0 = 0; TRISD2 = 0;               // LCD RS, E
    TRISD4 = 0; TRISD5 = 0; TRISD6 = 0; TRISD7 = 0; // LCD data
    
    // Enable weak pull-ups on PORTB for RB2, RB3, RB4
     // set bits 2,3,4
    OPTION_REG &= ~(1 << 7);                  // enable global pull-ups
    
    // Initial state
    GREEN_LED = 0; RED_LED = 0; ORANGE_LED = 0;
    Lcd_Init();
    Lcd_Print("System Ready");
    __delay_ms(1500);
    Lcd_Clear();
    
    uint8_t flameActive, pirActive, reedOpen;
    
    while (1) {
        flameActive = FLAME;
        pirActive   = PIR;
        reedOpen    = REED;
        
        // LED control with flame priority
        GREEN_LED = (pirActive && !flameActive);   // Green only if PIR active AND no flame
        RED_LED   = flameActive;                   // Red only for flame
        ORANGE_LED = (flameActive || pirActive || reedOpen);  // Orange if any sensor active
        
        // LCD display
        Lcd_SetCursor(0, 0);
        if (flameActive) {
            Lcd_Print("Flame detected ");
            Lcd_SetCursor(1, 0);
            Lcd_Print("DANGER!       ");
        }
        else if (pirActive) {
            Lcd_Print("Motion detected");
            Lcd_SetCursor(1, 0);
            Lcd_Print("                ");
        }
        else if (reedOpen) {
            Lcd_Print("Door open      ");
            Lcd_SetCursor(1, 0);
            Lcd_Print("Close it!      ");
        }
        else {
            Lcd_Print("Door closed    ");
            Lcd_SetCursor(1, 0);
            Lcd_Print("System armed   ");
        }
        
        __delay_ms(200);   // debounce & stable reading
    }
}