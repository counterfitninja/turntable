/* pecoTurntableV2

Add in adjuster switch code

just check motor is wired correctly
hall sensor can be triggered for testing
buttons can be tested
DCC tested

Stepper motor pins
https://lastminuteengineers.com/a4988-stepper-motor-driver-arduino-tutorial/
MS1 and MS2 must be HIGH for 1/8 step

1/8 step with testing between each half of step gives 3200 steps per rotation with Nema 17 stepper motor.

pins used

2 DCC interrupt dcc
3 step pin stepper
4 dir pin stepper
5 hall sensor
6 clockwise adjuster
7 anti clockwise adjuster

A4 SDA for eeprom
A5 SCL for eeprom

HOW IT WORKS

When the skecth is first run it will create an array of exits so of NUMTRACKS is set to 8 the array will contain 16 exits.
With DCC commands the 0 command will have a position of 100 while 1 will have a position of 1700
Select the position on the DCC controller and wait until the turntable has stopped moving.
If it is the first movement it will rotate to find it's index point first so if it rotates further than expected that is normal.
Once the turntable has stopped adjust the exit position with the adjuster buttons, the new value will then be saved to EEPROM so that it is remembered on restart.
Adjustments can be made any time the turntable has stopped.
When an adjustment is made the opposite direction will be set to 180 degrees automatically.


*/
//Configuration
//This value defines the number of pairs of exits. A pair mena sthe exit at either end of the tirntable bridge
//If you have an exit on one side with no exit on other side of turntable it still counts as a track
#define NUMTRACKS 8  //Once this value has been set the values on the DCC Address Array (valid Values 1 - 40);

const int dccAddressArray[NUMTRACKS] = { 100, 101, 102, 103, 104, 105, 106, 107 };  //change the number of values to suit your turntable DCC addresses.
/* if you have set NUMTRACKS to 3
NUMTRACKS 3
this line may look something like
const int dccAddressArray[NUMTRACKS] = (411,1023,210); //3 addresses of your choice
*/


//These can be changed if required
#define STEPPERSPEED 8000      //Higher values slow down the rotation speed
byte clockwise = 0;            //Swap clockwise and anti clockwise values if turntable spins the wrong way.
byte antiClockwise = 1;        //Swap clockwise and anti clockwise values if turntable spins the wrong way.
#define STEPSPERROTATION 3200  //this is the defalt for 1/8 steps on Nema 17 200 step motor (1600 steps * 2 for HIGH and LOW step)



#include "Wire.h"   //required for EEPROM
#define disk1 0x50  //Default Address of 24LC256 eeprom chip in Board
//NmraDcc library by Alex Shepherd version 2.0.17
#include "NmraDcc.h"  //required for DCC commands
NmraDcc Dcc;
DCC_MSG Packet;

//eeprom
byte updateEeprom = 0;
unsigned long eepromMillis;
int eepromTimer = 2000;  // will wait 2 seconds after last adjustment before updating eeprom


//buttons
const int clockwiseAdustPin = 6;
const int antiClockwiseAdjustPin = 7;
byte adjusterMove = 0;  //set to 1 when moving
unsigned long adjustMillis;
int adjustTimer = 1000;  //

//hall sensor
const int hallPin = 5;

byte hallPinState = 0;  //Goes low when triggered


//stepper motor
//enable pin connected to Gnd
const int StepPin = 3;  // Step pin
const int DirPin = 4;   //  Direction pin
const int enablePin = 8;

int stepDelay = STEPPERSPEED;             //step timing...adjust to make smooth/increase torque/speed
int stepsPerRotation = STEPSPERROTATION;  //Set the number of steps in rotation in case they are using different stepper or 1/4 steps
unsigned long stepMicros;                 //looks after timing of steps
boolean nextStep;                         //keeps track of stepPin

unsigned long currentMicros;  //the current time in microseconds
unsigned long currentMillis;  //the current time in milliseconds


byte currentDirection;             //keeps track of direction
byte indexed = 0;                  //0 means not indexed
int trackLocations[NUMTRACKS][2];  //Creates the array that stores the exit locations

int moveToTrackPos = -1;     //values need to BOTH be -1 to prevent stepper moving at start up
int moveToTrackArrayPos[2];  //array pos and direction
int turnTableCurrentPos = -1;
byte moveInprogress = 0;



// This function is called whenever a normal DCC Turnout Packet is received and we're in Output Addressing Mode
void notifyDccAccTurnoutOutput(uint16_t Addr, uint8_t Direction, uint8_t OutputPower) {
  Serial.print(Addr);
  Serial.print(" : ");
  Serial.println(Direction);
  int q;
  if (moveInprogress < 1 && adjusterMove < 1) {  //prevents commands being processed once move has started and when adjustment in progress
    for (q = 0; q < NUMTRACKS; q++) {            //work through the array
      if (Addr == dccAddressArray[q]) {
        moveToTrackArrayPos[0] = q;  //stores info for adjuster switches
        if (Direction == 1) {
          moveToTrackPos = trackLocations[q][0];
          moveToTrackArrayPos[1] = 0;  //stores info for adjuster switches
        } else {
          moveToTrackPos = trackLocations[q][1];
          moveToTrackArrayPos[1] = 1;  //stores info for adjuster switches
        }
        moveInprogress = 1;  //prevent more commands being received
        Serial.print("moveToTrackPos: ");
        Serial.println(moveToTrackPos);
        getTurntableDirection();  //Set the turntable direction
      }
    }
  }
}

void getTurntableDirection() {
  int findDirection;
  if (indexed < 1) {  //if the system isn't indexed always moves clockwise to find index position
    currentDirection = clockwise;
    turnTableCurrentPos = -1;  //set to -1 as not indexed yet
  } else {
    if (moveToTrackPos != turnTableCurrentPos) {  //not moving anywhere if already there
      findDirection = moveToTrackPos - turnTableCurrentPos;
      if (findDirection < 0) {
        findDirection = findDirection + stepsPerRotation;
      }
      if (findDirection > (stepsPerRotation / 2)) {
        currentDirection = antiClockwise;
      } else {
        currentDirection = clockwise;
      }
    }
  }
  digitalWrite(DirPin, currentDirection);
 // Serial.print("currentDirection: ");
 // Serial.println(currentDirection);
}


void stepperControl() {
  currentMicros = micros();
  byte hallSensorState;

  if (moveToTrackPos != turnTableCurrentPos) {      //need to move and not during adjustment
                                                    //if (moveToTrackPos != turnTableCurrentPos ) {      //need to move
    if (currentMicros - stepMicros >= stepDelay) {  //is it time to take a step
      nextStep = !nextStep;                         //swap next step state
      digitalWrite(StepPin, nextStep);
      stepMicros = currentMicros;
      if (turnTableCurrentPos > -1) {  //if it been indexed
        if (currentDirection == antiClockwise) {
          turnTableCurrentPos--;
          if (turnTableCurrentPos < 0) {
            turnTableCurrentPos = STEPSPERROTATION - 1;  //reset on rotation past index
          }
        } else {
          turnTableCurrentPos++;
          if (turnTableCurrentPos >= STEPSPERROTATION) {
            turnTableCurrentPos = 0;  //reset on rotation past index
          }
        }
        //Serial.println(turnTableCurrentPos);
        if (turnTableCurrentPos > 400 && turnTableCurrentPos < (stepsPerRotation - 400)) {
          indexed = 1;  //allows index to be updated as it's moved far enough to get away from magnet
        }
      }
      hallSensorState = digitalRead(hallPin);
      
      if (indexed < 2) {                      //not indexed so waiting for pin to go LOW
                                              
        if (currentDirection == clockwise) {  //only index in clockwise direction
                                             
          if (hallSensorState < 1) {
            Serial.println("INDEXED");
            turnTableCurrentPos = 0;  //index position
            indexed = 2;              //set to state 2...stops reindexing
          }
        }
      }
    }

  } else {               //arrived so no move required
    moveInprogress = 0;  //set ready for next command
  }
}
//Adjuster switches
void adjustTurntablePostionSettings() {
  if (indexed > 0 && moveInprogress == 0) {  //must be indexed, cannot be processing move
    if (digitalRead(clockwiseAdustPin) > 0) {
      updateEeprom = 1; //set eeprom update flag
      eepromMillis = currentMillis; //reset timer
      digitalWrite(DirPin, clockwise);
      if (currentMicros - stepMicros >= stepDelay) {  //is it time to take a step
        nextStep = !nextStep;                         //swap next step state
        digitalWrite(StepPin, nextStep);
        stepMicros = currentMicros;
        turnTableCurrentPos++;  //update turntable position
        moveToTrackPos++;       //needs to be updated or turntable will move back to position
        if (moveToTrackPos >= STEPSPERROTATION) {
          moveToTrackPos = 0;  //reset on rotation past index
        }
        if (turnTableCurrentPos >= STEPSPERROTATION) {
          turnTableCurrentPos = 0;  //reset on rotation past index
        }
        if (moveToTrackArrayPos[1] == 0) {
          trackLocations[moveToTrackArrayPos[0]][0] = turnTableCurrentPos;
          trackLocations[moveToTrackArrayPos[0]][1] = turnTableCurrentPos + (stepsPerRotation / 2);
          if (trackLocations[moveToTrackArrayPos[0]][1] > stepsPerRotation) {
            trackLocations[moveToTrackArrayPos[0]][1] = trackLocations[moveToTrackArrayPos[0]][1] - stepsPerRotation;
          }
        } else {
          trackLocations[moveToTrackArrayPos[0]][1] = turnTableCurrentPos;
          trackLocations[moveToTrackArrayPos[0]][0] = turnTableCurrentPos + (stepsPerRotation / 2);
          if (trackLocations[moveToTrackArrayPos[0]][0] > stepsPerRotation) {
            trackLocations[moveToTrackArrayPos[0]][0] = trackLocations[moveToTrackArrayPos[0]][0] - stepsPerRotation;
          }
        }
      }
    } else {  //will not process both pins together
      if (digitalRead(antiClockwiseAdjustPin) > 0) {
        updateEeprom = 1; //set eeprom update flag
        eepromMillis = currentMillis; //reset timer
        digitalWrite(DirPin, antiClockwise);
        if (currentMicros - stepMicros >= stepDelay) {  //is it time to take a step
          nextStep = !nextStep;                         //swap next step state
          digitalWrite(StepPin, nextStep);
          stepMicros = currentMicros;
          turnTableCurrentPos--;  //update turntable position
          moveToTrackPos--;       //needs to be updated or turntable will move back to position
          if (moveToTrackPos < 0) {
            moveToTrackPos = STEPSPERROTATION - 1;  //reset on rotation past index
          }
          if (turnTableCurrentPos < 0) {
            turnTableCurrentPos = STEPSPERROTATION - 1;  //reset on rotation past index
          }
          if (moveToTrackArrayPos[1] == 0) {
            trackLocations[moveToTrackArrayPos[0]][0] = turnTableCurrentPos;
            trackLocations[moveToTrackArrayPos[0]][1] = turnTableCurrentPos + (stepsPerRotation / 2);
            if (trackLocations[moveToTrackArrayPos[0]][1] > stepsPerRotation) {
              trackLocations[moveToTrackArrayPos[0]][1] = trackLocations[moveToTrackArrayPos[0]][1] - stepsPerRotation;
            }
          } else {
            trackLocations[moveToTrackArrayPos[0]][1] = turnTableCurrentPos;
            trackLocations[moveToTrackArrayPos[0]][0] = turnTableCurrentPos + (stepsPerRotation / 2);
            if (trackLocations[moveToTrackArrayPos[0]][0] > stepsPerRotation) {
              trackLocations[moveToTrackArrayPos[0]][0] = trackLocations[moveToTrackArrayPos[0]][0] - stepsPerRotation;
            }
          }
        }
      }
    }
  }
}



void setup() {
 // delay(2000);
  Serial.begin(9600);                                     //Standard Serial Output to Serial monitor
  Serial.println(F(__FILE__ " " __DATE__ " " __TIME__));  //File details
  //Stepper
  pinMode(StepPin, OUTPUT);
  pinMode(DirPin, OUTPUT);
  pinMode(enablePin, OUTPUT);
  digitalWrite(enablePin,HIGH);//disbale stepper during start up
  //NMRA DCC
  // Setup which External Interrupt, the Pin it's associated with that we're using and enable the Pull-Up
  Dcc.pin(0, 2, 1);
  // Call the main DCC Init function to enable the DCC Receiver
  Dcc.init(MAN_ID_DIY, 10, CV29_ACCESSORY_DECODER | CV29_OUTPUT_ADDRESS_MODE, 0);

  //wire I2C
  Wire.begin();
  //scans I2C and should return an address of 0x50 if all is well
  scani2c();
  eepromGetData();  //get data from eeprom for turntable positions
  
  //hall sensor
  pinMode(hallPin, INPUT);
  //buttons
  pinMode(clockwiseAdustPin, INPUT);
  pinMode(antiClockwiseAdjustPin, INPUT);
  
  delay(1500);//Let every settle
  digitalWrite(enablePin,LOW);//enable stepper 
}

void loop() {
  currentMillis = millis();          //used for timing
  Dcc.process();                     //process incoming DCC Commands
  stepperControl();                  //deals with stepper movement
  adjustTurntablePostionSettings();  //Adjuster switches
  eepromUpdate();                    //checks if it's safe to update eeprom after adjustments
}
