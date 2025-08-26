#include <wiringPiI2C.h>
#include <wiringPi.h>
#include <stdlib.h>
#include <stdio.h>
#include <softPwm.h>

#define SERVO     1
#define HUMAN     4
#define GREEN    10
#define RED      11

// Define LCD related parameters
#define I2C_ADDER            0x27 //I2C device address
#define LINE1                0x80 // 1st line
#define LINE2                0XC0 // 2nd line
#define LCD_BACKLIGHT        0x08 // On
#define ENABLE         0b00000100 //Enable bit

// Define some device constants
#define LCD_CHR 1 // Mode - Sending data
#define LCD_CMD 0 // Mode - Sending command

// Function prototype declaration
// Functions related LCD
// Using I2C communication
void lcd_init(void); 
void lcd_byte(int bits, int mode);
void lcd_toggle_enable(int bits);
void lcdLoc(int line); 
void ClrLcd(void);
void typeln(const char *s);

// Functions related Servomotor
// Using threads for multitasking
void *servoControl(void *arg); 

// Functions related PIR & LED
void ledbasedPIRControl();

// Global variable
int fd;
int service_time = 0;
int service_time_sec = 0;
float left_time = 0.0;
char buffer[20];
char array1[] = "Sharing-Mobility";
char array2[] = "Safe-System";
char array3[] = "Start System";
char array4[] = "Available minutes : ";
char array5[] = "System Running..";
char array6[] = "Left Time ";
char array7[] = "End System";

int main()
{
        // WiringPi Reset
        if(wiringPiSetup() == -1) exit(1);

        // Pin Mode Settings
        pinMode(HUMAN, INPUT);
        pinMode(GREEN, OUTPUT);
        pinMode(RED, OUTPUT);

        // Initial Setup of I2C Communication
        fd = wiringPiI2CSetup(I2C_ADDER);
        lcd_init(); // setup LCD

        // SYSTEM OPERATION
        // Print Start Comment
        // Output to terminal screen and LCD screen
        printf("Sharing-Mobility Safe System\n");
        lcdLoc(LINE1);
        typeln(array1);
        lcdLoc(LINE2);
        typeln(array2);
        delay(3000);
        ClrLcd();

        // Enter Usage Time
        // Enter values from the terminal screen
        printf("Enter usage time(minute) : ");
        scanf("%d", &service_time);
        service_time_sec = 60 * service_time; // usage time(minute) -> usage time(second)

        // Start System
        // Output to terminal screen and LCD screen
        printf("\n-----------Start System----------\n");
        printf("Total usage time : %d minute\n", service_time);
        snprintf(buffer, sizeof(buffer), "%d minutes", service_time);
        lcdLoc(LINE1);
        typeln(array3);
        delay(2000);
        ClrLcd();
        lcdLoc(LINE1);
        typeln(array4);
        lcdLoc(LINE2);
        typeln(buffer);
        delay(2000);
        ClrLcd();
        
        // Create Servomotor Thread
        pthread_t servo_thread;
        if(pthread_create(&servo_thread, NULL, servoControl, NULL) != 0)
        {
                perror("Failed to create servo thread");
                exit(1);
        }

        ledbasedPIRControl(); // LED & PIR Control

        pthread_cancel(servo_thread); // Servomotor Control : running a thread
        pthread_join(servo_thread, NULL);

        // End System
        // Output to terminal screen and LCD screen
        digitalWrite(RED, LOW);
        digitalWrite(GREEN, LOW);
        printf("\n----------------End System----------------\n");
        ClrLcd();
        lcdLoc(LINE1);
        typeln(array7);
        delay(2000);

        // Print Ending Comment
        // Output to terminal screen and LCD screen
        ClrLcd();
        printf("Sharing-Mobility Safe System\n");
        lcdLoc(LINE1);
        typeln(array1);
        lcdLoc(LINE2);
        typeln(array2);
        delay(3000);
        ClrLcd();

        return 0;
}

// LCD Function
// for LCD display
// this allows use of any size string
void typeln(const char *s)
{
        while(*s) lcd_byte(*(s++), LCD_CHR);
}

// go to location on LCD
void lcdLoc(int line)
{
        lcd_byte(line, LCD_CMD);
}

// clear lcd
void ClrLcd(void)
{
        lcd_byte(0x01, LCD_CMD);
        lcd_byte(0x02, LCD_CMD);
}

void lcd_byte(int bits, int mode)
{
        // Send byte to data pins
        // bits = the data
        // mode = 1 for data, 0 for command
        int bits_high;
        int bits_low;
        // uses the two half byte writes to LCD
        bits_high = mode | (bits & 0xF0) | LCD_BACKLIGHT ;
        bits_low = mode | ((bits << 4) & 0xF0) | LCD_BACKLIGHT ;

        // High bits
        wiringPiI2CReadReg8(fd, bits_high);
        lcd_toggle_enable(bits_high);

        // Low bits
        wiringPiI2CReadReg8(fd, bits_low);
        lcd_toggle_enable(bits_low);
}

void lcd_toggle_enable(int bits)
{
        //Toggle enable pin on LCD display
        delayMicroseconds(500);
        wiringPiI2CReadReg8(fd, (bits | ENABLE));
        delayMicroseconds(500);
        wiringPiI2CReadReg8(fd, (bits & ~ENABLE));
        delayMicroseconds(500);
}

// lcd initialization
void lcd_init()
{
        //Initialise display
        lcd_byte(0x33, LCD_CMD);// Initialise
        lcd_byte(0x32, LCD_CMD);// Initialise
        lcd_byte(0x06, LCD_CMD);// Cursor move direction
        lcd_byte(0x0C, LCD_CMD);// 0x0f On, Blink Off
        lcd_byte(0x28, LCD_CMD);// Data length, number of lines, font size
        lcd_byte(0x01, LCD_CMD);// Clear display
        delayMicroseconds(500);
}

// Servomotor Function
// control servomotor
// thread configuration for multitasking
void *servoControl(void *arg)
{
        int pos = 5; // position
	int dir = 1; // direction
	softPwmCreate(SERVO, 0, 200);

	while(1) {
		pos += dir;
		if( pos < 5 || pos > 25)
		{
			dir *= -1;
		}
		softPwmWrite(SERVO, pos);
		delay(10);
	}

	return NULL;

}

// LED Control (based PIR result)
// added Time-out calculate
void ledbasedPIRControl()
{
        int count = 0;

        while(1)
        {
                lcdLoc(LINE1);
                typeln(array5);

                int state = digitalRead(HUMAN); // PIR sensor action

                // Determine LED color from PIR value
                // Read PIR values from every second
                if(state == HIGH) // person reconition
                {
                        digitalWrite(RED, HIGH); // LED - red display
                        digitalWrite(GREEN, LOW);
                        printf("Human detection\n");
                }
                else
                {
                        digitalWrite(RED, LOW);
                        digitalWrite(GREEN, HIGH); // LED - green display
                        printf("No detection\n");
                }
                
                // Service time is also calculated every second based on PIR Read.
                if(count <= service_time_sec)
                {
                        if(count % 60 == 0) // Check the remaining time every minute
                        {
                                left_time = 0;
                                memset(buffer, '\0', sizeof(buffer));
                                left_time = (service_time_sec - count)/60;
                                // Output to terminal screen and LCD screen
                                printf("\nThere are %.f minutes left\n", left_time);
                                snprintf(buffer, sizeof(buffer), "Left-time : %.f(m)", left_time);
                                lcdLoc(LINE2);
                                typeln(buffer);
                        }
                }
                else
                {
                        printf("Service time is over\n");
                        break;
                }
                // Synchronize the system 
                // by matching the increase rate of count and delay.
                count++;
                delay(1000);
        }

        return 0;

}
