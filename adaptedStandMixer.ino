/*
 * Date Created: 1 May 2026
 * Description: This script controls the speed of a motor through the RoboDyn AC
                Dimmer Module using an input signal from 3 push buttons (Speed Up,
                Speed Down, E-Stop). It also implements a variety of safety features
                including button debouncing, an E-Stop Lockout Window, and software
                integrated button preemption for E-Stop. It also controls cosmetic 
                features such as a speed level indicating LED array and flashing LEDs 
                signaling E-Stop Activation. This program was written for the Marquette 
                University Engineering Senior Design Group B20 of the 2025-2026 Academic Year.
 * Author: Owen Mongoven
 */

#include <RBDdimmer.h>

const int ZC_PIN = 2;    //Zero Cross on triac
const int PSM_PIN = 5;    // PSM on triac

const int E_STOP_PIN = 3; //Button pin
const int DOWN_BUTTON_PIN = 7; // Button pin
const int UP_BUTTON_PIN = 8; // Button pin

int dimmerState = 0; // Power Level Index
int speed = 0; 

bool eStopTriggered = false;

unsigned long lastDebounce = 0; //time stamp of button press
unsigned long delayTime = 250; //debounce time
unsigned long offtime = 0;

unsigned long lastEStop = 0; //time stamp of button press
unsigned long eStopDebounce = 0;
unsigned long speedDelayTime = 100;
unsigned long eStopDelayTime = 100;
unsigned long eStopTime = 5000; //debounce time

int eStopState;
int buttonState;

const int LED1 = 15; //A1
const int LED2 = 16; //A2
const int LED3 = 4;
const int LED4 = 6;
const int LED5 = 9;
int blinkID = -1;

bool blinkState = false;
unsigned long blinkTime = 500;
unsigned long eStopBlinkTime = 250;
unsigned long lastBlink = 0;

int powerLevel[11] = {0, 37, 38, 40, 42, 43, 45, 47, 52, 65, 80}; // safe operating speeed for motor btwn 35-80%
dimmerLamp dimmer(PSM_PIN); //define AC Dimmer

//Function Prototypes
void checkEStop();
void checkUp();
void checkDown();
void handleEStop();
void upButtonPress(bool locked);
void downButtonPress();
void updateLEDs(int level);

void setup() {
    lastDebounce = millis();
    lastBlink = millis();
    Serial.begin(9600); // Initialize Serial
    pinMode(UP_BUTTON_PIN, INPUT_PULLUP);    // Button Input (resting state: HIGH)
    pinMode(DOWN_BUTTON_PIN, INPUT_PULLUP);    // Button Input (resting state: HIGH)
    pinMode(E_STOP_PIN, INPUT_PULLUP);
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(LED1, OUTPUT);
    pinMode(LED2, OUTPUT);
    pinMode(LED3, OUTPUT);
    pinMode(LED4, OUTPUT);
    pinMode(LED5, OUTPUT);

    dimmer.begin(NORMAL_MODE, OFF); // Iniialize AC Dimmer
    speed = powerLevel[dimmerState]; // set power based on dimmerState
    dimmer.setPower(speed);
}// end setup

void checkEStop(){
    //Check E-Stop
    eStopState = digitalRead(E_STOP_PIN);
    //Button press detection
    if(!eStopState){
        eStopDebounce = millis();
    }
    //Debounce
    while(((millis() - eStopDebounce) < eStopDelayTime) && !eStopState){
        eStopState = digitalRead(E_STOP_PIN);
    }
    //Successful press function call
    if(!eStopState){
        handleEStop();
    }
}
void checkUp(){
    //Check Up Button
    buttonState = digitalRead(UP_BUTTON_PIN);
    //Button press detection
    if(!buttonState){
        lastDebounce = millis();
        //Minimum Input Threshold Debounce
        while(((millis() - lastDebounce) < speedDelayTime) && !buttonState){
            buttonState = digitalRead(UP_BUTTON_PIN);
            checkEStop(); //Preemption
        }
        //Activation Delay
        if(!buttonState){
            while((millis() - lastDebounce) < delayTime){
                checkEStop(); //Preemption
            }
            // Falling Edge Activation
            while(!buttonState){
                buttonState = digitalRead(UP_BUTTON_PIN); //update button state
                checkEStop(); //Preemption
            }
            upButtonPress(eStopTriggered); //Up Button Press Routine
        }
    }
}

void checkDown(){
    //Check Down Button
    buttonState = digitalRead(DOWN_BUTTON_PIN);
    //Button press detection
    if(!buttonState){
        lastDebounce = millis();
    }
    //Minimum Input Threshold Debounce
    while(((millis() - lastDebounce) < speedDelayTime) && !buttonState){
        buttonState = digitalRead(DOWN_BUTTON_PIN);
        checkEStop(); //Preemption
    } 
    //Activation Delay
    if(!buttonState){
        while((millis() - lastDebounce) < delayTime){
                checkEStop(); //Preemption
            }
        // Falling Edge Activation
        while(!buttonState){
            buttonState = digitalRead(DOWN_BUTTON_PIN); //update button state
            checkEStop(); //Preemption
        }
        downButtonPress(); //Down Button Press Routine
    }    
}

void handleEStop(){
    //system shutdown
    dimmer.setPower(0);
    dimmer.setState(OFF);
    dimmerState = 0;
    speed = powerLevel[dimmerState];
    lastEStop = millis();
    eStopTriggered = true;
    //E-Stop Lockout
    while((millis() - lastEStop) < eStopTime){
        //E-Stop LED Blinking
        if((millis() - lastBlink) > eStopBlinkTime){
            blinkState = !blinkState;
            lastBlink = millis();
        }
        digitalWrite(LED1, blinkState);
        digitalWrite(LED2, blinkState);
        digitalWrite(LED3, blinkState);
        digitalWrite(LED4, blinkState);
        digitalWrite(LED5, blinkState);
    } //5s off time
    updateLEDs(dimmerState);
    eStopTriggered = false;
}

//Button Press Routine
void upButtonPress(bool locked){
    if(!locked){
            dimmerState++; //increment index
        
        // Don't Exceed Level 10
        if (dimmerState > 10){
            dimmerState = 10;
        }
        //Turn on if off
        else{
            if(dimmer.getState() == OFF){
                dimmer.setState(ON);
            }
            speed = powerLevel[dimmerState]; // set speed to new state
            dimmer.setPower(speed);
        }
        //Update Speed Level Indicator
        updateLEDs(dimmerState);
    }
}//end upButtonPress

//Button Press Routine
void downButtonPress(){
    dimmerState--; //dencrement index
    
    // don't decrease below 0
    if (dimmerState <= 0){
        dimmerState = 0;
        dimmer.setState(OFF); //turn off motor
    }
    else{
        //turn on if off
        if(dimmer.getState() == OFF){
            dimmer.setState(ON);
        }
        speed = powerLevel[dimmerState]; // set speed to new state
        dimmer.setPower(speed);
    }
    //Update LED Speed Indicator
    updateLEDs(dimmerState);
}//end buttonPress

void updateLEDs(int level) {
    // Turn all LEDs OFF first
    digitalWrite(LED1, LOW);
    digitalWrite(LED2, LOW);
    digitalWrite(LED3, LOW);
    digitalWrite(LED4, LOW);
    digitalWrite(LED5, LOW);
    blinkID = -1;

    //Set LED Array State
    switch(level) {
        case 1: //Speed 1
            blinkID = LED1;
            break;
        case 2: //Speed 2
            digitalWrite(LED1, HIGH);
            break;

        case 3: //Speed 3
            digitalWrite(LED1, HIGH);
            blinkID = LED2;
            break;
        
        case 4: //Speed 4
            digitalWrite(LED1, HIGH);
            digitalWrite(LED2, HIGH);
            break;

        case 5: //Speed 5
            digitalWrite(LED1, HIGH);
            digitalWrite(LED2, HIGH);
            blinkID = LED3;
            break;

        case 6: //Speed 6
            digitalWrite(LED1, HIGH);
            digitalWrite(LED2, HIGH); 
            digitalWrite(LED3, HIGH);
            break;

        case 7: //Speed 7
            digitalWrite(LED1, HIGH);
            digitalWrite(LED2, HIGH);
            digitalWrite(LED3, HIGH);
            blinkID = LED4;
            break;
        
        case 8: //Speed 8
            digitalWrite(LED1, HIGH);
            digitalWrite(LED2, HIGH);
            digitalWrite(LED3, HIGH);
            digitalWrite(LED4, HIGH);
            break;

        case 9: //Speed 9
            digitalWrite(LED1, HIGH);
            digitalWrite(LED2, HIGH);
            digitalWrite(LED3, HIGH);
            digitalWrite(LED4, HIGH);
            blinkID = LED5;
            break;
        case 10: //Speed 10
            digitalWrite(LED1, HIGH);
            digitalWrite(LED2, HIGH);
            digitalWrite(LED3, HIGH);
            digitalWrite(LED4, HIGH);
            digitalWrite(LED5, HIGH);
            break;

        default:
            // level 0 → all LEDs stay off
            break;
    }
}

void loop() {

    //Check E-Stop
    checkEStop();      
    checkUp();
    checkDown();

    //Blink blinking LED
    if((millis() - lastBlink) > blinkTime){
        blinkState = !blinkState;
        lastBlink = millis();
    }
    digitalWrite(blinkID, blinkState);
} //end loop