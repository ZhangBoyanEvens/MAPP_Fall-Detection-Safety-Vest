#include <chrono>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ctime>
#undef __ARM_FP
#include "mbed.h"
#include "lcd.h" 
#include <chrono>
InterruptIn Overridebutton(PA_15); // override button 
InterruptIn reset(PC_12); // the reset button
DigitalOut buzzer(PB_14);// the warning buzzer
InterruptIn Keypad_DA (PB_13); //74C922 DA output
BusIn Keypad_Data(PB_8, PB_9, PB_10, PB_11);
Timer t; 
using namespace std::chrono;
// Maximum number of element the application buffer can contain
#define MAXIMUM_BUFFER_SIZE    32
#define UART2_TX    PC_10
#define UART2_RX    PC_11
static BufferedSerial serial_port_esp32(UART2_TX, UART2_RX); 
unsigned char warning[] = "You seems to be fall";
unsigned char message[] = "Call 995-Emergency"; 
unsigned char msgEmergency[] = "Calling 995...."; 
unsigned char msgReset[] = "Cancel: Press button 2"; 
unsigned char introMsg1[] = "Button 1: Emergency"; 
unsigned char introMsg2[] =  "Button 2: Reset";
unsigned char Msg1[] = "Emergency in";  
unsigned char key[3] = {'0', '0', '0'};
char resetSignal = 'R'; //reset signal 
char emergencySignal = 'E'; // Emergency signal
char overrideSignal = 'M'; 
const unsigned char lookupTable[] = {'1', '2','3','F','4','5','6','E','7','8','9','D','A','0','B','C'}; 
// function prototypes
bool fall = false; 
volatile bool reset_pressed = false; 
volatile bool keyPressed = false;
volatile bool override_pressed = false; 
bool introShown = false; 
int keyCount = 0;  
bool timeout = false;
void override(void);
void cancel(void); 
void emergency_press(void); 
char getkey(void); 
void resetFlags(void); 
void introLCD(void); 
void countDownEmergency(void); 
void keypad_isr(void){
    keyPressed = true;
    printf("Keypad interrupt triggered \n");  
}
char getkey(void){	
    // Optional: set mode as PullUp/PullDown/PullNone/OpenDrain
    Keypad_Data.mode(PullNone);

    char keycode = 0;
     
    while (Keypad_DA == 0);      //wait for key to be pressed

    // read the bus and mask out bits not being used
    keycode = Keypad_Data & Keypad_Data.mask();    

    // output to COM port for debugging
    printf("Key pressed: 0x%04X \n", keycode);

    while (Keypad_DA == 1);      //wait for key to be released

    //Look up table to find the key pressed
    return (lookupTable[keycode]);
    
}
// Interrupt function (ISR) when the override button is pressed 
void override(void){
    override_pressed = true;  // fall = true
    printf("Override button is running2\n");
}
// if the reset button is pressed within 1 minutes ISR
void cancel(void){
    reset_pressed = true; // fall = false
    printf("Cancel button is running\n "); 
}
void resetFlags(void){
    fall = false;
    timeout = false;
    keyPressed = false;
    override_pressed = false;
    introShown = false; 
    reset_pressed = false; 
    keyCount = 0;
    buzzer = 0;
}
void introLCD(void){
    lcd_Clear();  
    lcd_write_cmd(0x80);
    for(int i = 0; introMsg1[i]!='\0';i++){
        lcd_write_data(introMsg1[i]); 
    } 
    lcd_write_cmd(0xC0); 
    for(int i = 0; introMsg2[i]!='\0';i++){
        lcd_write_data(introMsg2[i]); 
    }
}
void countDownEmergency(void){
    // this one should be count down from 10 seconds and blinking 

}
int main(){
    printf("This is MAPP Project running on Mbed OS %d.%d.%d.\n", MBED_MAJOR_VERSION, MBED_MINOR_VERSION, MBED_PATCH_VERSION);
    lcd_init(); 
    buzzer = 0; 
    bool timeoutExpired = false; 
    serial_port_esp32.set_baud(9600);
    serial_port_esp32.set_format(
        /* bits */ 8,
        /* parity */ BufferedSerial::None,
        /* stop bit */ 1
    );
    char bufRx[MAXIMUM_BUFFER_SIZE] = {0};
    Overridebutton.fall(&override); // PA_15 is active-low 
    reset.fall(&cancel); // PC_12 is active-low
    Keypad_DA.rise(&keypad_isr); 
    introLCD();  
    while(fall == false){ 
        if(introShown == true){
            printf("Stage 1"); 
            introLCD(); 
        }
        resetFlags();
        if(serial_port_esp32.readable()){
            uint32_t num2 = serial_port_esp32.read(bufRx, sizeof(bufRx));   
            if(num2>0){
                if(bufRx[0] == 'F'){ 
                printf("Stage2\n");
                fall = true;  
                t.start(); 
                lcd_Clear();
                lcd_write_cmd(0x80);
                for(int i = 0; warning[i]!='\0';i++){
                    lcd_write_data(warning[i]); 
                } 
                lcd_write_cmd(0xC0);
                for(int i = 0; msgReset[i]!='\0'; i++){
                    lcd_write_data(msgReset[i]);
                }
                while (duration_cast<seconds>(t.elapsed_time()).count() <= 60) {  
                    if(reset_pressed == true){ 
                    fall = false; 
                    serial_port_esp32.write(&resetSignal, 1); 
                    introShown = true; 
                    t.stop();
                    t.reset(); 
                    lcd_Clear(); 
                    break; 
                    }
                    if(override_pressed == true){
                    break;
                        }
                    }
                }  
            } 
        }
        if(override_pressed == true){  
            fall = true; 
            serial_port_esp32.write(&overrideSignal, 1);
            lcd_Clear();
            lcd_write_cmd(0x80); 
            for(int i = 0; msgReset[i]!='\0';i++){
            lcd_write_data(msgReset[i]); 
            }
            for(int i = 8; i>=0; i--){
                if(reset_pressed == true){ // if the reset button is being pressed within 8 counts
                fall = false; 
                serial_port_esp32.write(&resetSignal, 1); 
                override_pressed = false;
                introShown = true;   
                lcd_Clear(); 
                break; 
            }
            lcd_write_cmd(0xC0); 
            lcd_write_data(' '); 
            lcd_write_cmd(0xC0); 
            lcd_write_data(i + '0');
            thread_sleep_for(1000);  
            }  
        }
        if(fall == true){ // if fall is still true with no reset button is pressed 
            break; 
        } 
    } 
    printf("Stage4\n"); 
    if(fall == true){ 
    lcd_Clear(); 
    t.stop(); 
    t.reset(); 
    buzzer = 1;
    printf("Stage 5\n"); 
    t.start();   
    lcd_write_cmd(0xC0); 
    keyPressed = false; 
    keyCount = 0; 
    do{
        keyPressed = false; 
        keyCount = 0;
        lcd_Clear(); 
        lcd_write_cmd(0x80); 
        for(int i = 0; message[i]!='\0'; i++){
            lcd_write_data(message[i]);
        }
        lcd_write_cmd(0xC0);
        while(keyCount < 3){ 
        if(duration_cast<seconds>(t.elapsed_time()).count()>30){
            timeout = true; 
            break; 
        }
        if(keyPressed == true){
            keyPressed = false; 
            key[keyCount] = getkey(); 
            lcd_write_data(key[keyCount]);
            keyCount++; 
        }
        if(reset_pressed == true){
            fall = false; 
            serial_port_esp32.write(&resetSignal, 1); 
            lcd_Clear(); 
            break; 
            }
        }
        if(fall == false || timeout == true){
            break; 
        }
        if((key[0]=='9' && key[1]=='9' && key[2]=='5')){ 
        printf("Stage 6\n"); 
        serial_port_esp32.write(&emergencySignal, 1);  
        break;
        }
    } while(key[0]!='9' && key[1]!='9' && key[2]!='5');
    lcd_Clear(); 
    lcd_write_cmd(0x80); 
    for(int i = 0; msgEmergency[i]!='\0'; i++){
        lcd_write_data(msgEmergency[i]);
    }
    printf("Stage 7");
    t.stop(); 
    t.reset(); 
    buzzer = 0; 
    }
    resetFlags(); 
}


