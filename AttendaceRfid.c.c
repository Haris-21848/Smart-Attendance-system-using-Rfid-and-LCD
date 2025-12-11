

#include <xc.h>
#include <string.h>
#include <stdio.h>

#define _XTAL_FREQ 20000000UL

// CONFIGURATION BITS
#pragma config FOSC = HS        // High Speed Crystal
#pragma config WDTE = OFF       // Watchdog Timer Off
#pragma config PWRTE = OFF      // Power-up Timer Off
#pragma config BOREN = ON       // Brown-out Reset On
#pragma config LVP = OFF        // Low Voltage Programming Off
#pragma config CPD = OFF        // Data Code Protection Off
#pragma config CP = OFF         // Code Protection Off


#define RS PORTBbits.RB2
#define EN PORTBbits.RB3
#define D4 PORTDbits.RD4
#define D5 PORTDbits.RD5
#define D6 PORTDbits.RD6
#define D7 PORTDbits.RD7

// BUZZER PIN
#define BUZZER PORTBbits.RB1


const char allowed_IDs[4][13] = {
    "02006870A5BF",
    "020069BF6DB9",
    "02006A16B3CD",
    "020068760A47"
};

// FUNCTION PROTOTYPES
void LCD_Initialization(void);
void LCD_Command(unsigned char);
void LCD_Char(unsigned char);
void LCD_String(const char *);
void LCD_Clear(void);
void LCD_Set_Cursor(unsigned char, unsigned char);

void UART_Initialization(void);
char UART_Read(void);
void UART_Flush(void);

void Process_Card(char *);


void main(void)
{
    // PORT CONFIGURATION
    ADCON1 = 0x06; // All pins digital
    CMCON = 0x07;  // Comparators off

    TRISD = 0x00;  
    PORTD = 0x00;

    TRISB = 0x00;  
    PORTB = 0x00;

    
    TRISCbits.TRISC7 = 1; // RX Input
    TRISCbits.TRISC6 = 0; // TX Output

    UART_Initialization();
    LCD_Initialization();

    LCD_Clear();
    LCD_String(" RFID Attendance");
    LCD_Set_Cursor(2, 1);
    LCD_String("  System Ready  ");
    __delay_ms(2000);

    while (1)
    {
        LCD_Clear();
        LCD_String("Scan Card...");
        
        char cardID[13]; 
        int index = 0;
        
        // Clear buffer
        memset(cardID, 0, 13);

       
        while (index < 12)
        {
            char incoming = UART_Read();

            
            if ((incoming >= '0' && incoming <= '9') || (incoming >= 'A' && incoming <= 'Z'))
            {
                cardID[index] = incoming;
                index++;
            }
        }
        cardID[12] = '\0'; // Null terminate string

        // Process the read ID
        Process_Card(cardID);
        
        // Small delay before next scan to prevent double reading
        __delay_ms(1000); 
        UART_Flush(); 
    }
}


void Process_Card(char *scannedID)
{
    unsigned char found = 0;
    
    LCD_Clear();
    LCD_String("ID:");
    LCD_String(scannedID); 
    __delay_ms(1000);

    
    for(int i = 0; i < 4; i++)
    {
        if(strcmp(scannedID, allowed_IDs[i]) == 0)
        {
            found = 1;
            break;
        }
    }

    LCD_Set_Cursor(2,1);
    
    if(found)
    {
        LCD_String("Attendance marked");
        BUZZER = 0;
        __delay_ms(1000); 
    }
    else
    {
        LCD_String("Invalid Card");
       
        BUZZER = 1; 
        __delay_ms(1000); 
        BUZZER = 0;
    }
}


void UART_Initialization(void)
{
    // SPBRG for 9600 Baud @ 20MHz
    // Formula: ((20000000 / 9600) / 16) - 1 = 129.2 -> 129
    SPBRG = 129; 
    
    TXSTAbits.BRGH = 1;  // High Speed
    TXSTAbits.SYNC = 0;  // Asynchronous
    TXSTAbits.TXEN = 1;  // Enable TX

    RCSTAbits.SPEN = 1;  // Enable Serial Port
    RCSTAbits.CREN = 1;  // Enable Continuous Receive
}

char UART_Read(void)
{
    // Wait for data
    while (!PIR1bits.RCIF);

    // Check for Overrun Error
    if (RCSTAbits.OERR)
    {
        RCSTAbits.CREN = 0;
        NOP();
        RCSTAbits.CREN = 1;
    }

    return RCREG;
}

void UART_Flush(void)
{
    
    unsigned char temp;
    while(PIR1bits.RCIF)
    {
        temp = RCREG;
    }
}


void LCD_Pulse_Enable(void)
{
    EN = 1;
    __delay_us(50); // Increased slightly for stability
    EN = 0;
    __delay_us(50);
}

void LCD_Command(unsigned char cmd)
{
    RS = 0;
    // Upper Nibble
    D4 = (cmd >> 4) & 1;
    D5 = (cmd >> 5) & 1;
    D6 = (cmd >> 6) & 1;
    D7 = (cmd >> 7) & 1;
    LCD_Pulse_Enable();
    // Lower Nibble
    D4 = cmd & 1;
    D5 = (cmd >> 1) & 1;
    D6 = (cmd >> 2) & 1; 
    D7 = (cmd >> 3) & 1;
    LCD_Pulse_Enable();
    __delay_ms(2);
}

void LCD_Char(unsigned char data)
{
    RS = 1;
    // Upper Nibble
    D4 = (data >> 4) & 1;
    D5 = (data >> 5) & 1; 
    D6 = (data >> 6) & 1;
    D7 = (data >> 7) & 1;
    LCD_Pulse_Enable();
    // Lower Nibble
    D4 = data & 1;
    D5 = (data >> 1) & 1;
    D6 = (data >> 2) & 1;
    D7 = (data >> 3) & 1;
    LCD_Pulse_Enable();
    __delay_ms(1);
}

void LCD_String(const char *s)
{
    while (*s) LCD_Char(*s++);
}

void LCD_Clear(void)
{
    LCD_Command(0x01);
    __delay_ms(2);
}

void LCD_Set_Cursor(unsigned char row, unsigned char col)
{
    unsigned char pos[] = {0x80, 0xC0};
    LCD_Command(pos[row-1] + (col-1));
}

void LCD_Initialization(void)
{
    __delay_ms(20);
   
    RS = 0;
    
   
    D4=1; D5=1; D6=0; D7=0; // 0x03
    LCD_Pulse_Enable(); __delay_ms(5);
    LCD_Pulse_Enable(); __delay_us(200);
    LCD_Pulse_Enable(); __delay_us(200);
    
    D4=0; D5=1; D6=0; D7=0; // 0x02 (Set 4-bit mode)
    LCD_Pulse_Enable();
    
    LCD_Command(0x28); // 2 lines, 5x7 matrix
    LCD_Command(0x0C); // Display ON, Cursor OFF
    LCD_Command(0x06); // Increment Cursor
    LCD_Command(0x01); // Clear Display
}