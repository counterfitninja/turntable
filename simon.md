So first the hardware.

Starting top left in the photo.
12v DC power supply, this drives the board and the stepper motor. 12v + terminal is painted red.

Next the stepper motor driver. the power pin is top right of the stepper motor, again you will find red paint to identify it.

As you can see I used an old Nano, I'm told the Nano every is a straight replacement but photo gives orientation.

Voltage regulator drops the 12v to 8v for the Nano as this reduces strain on the Nano voltage regulator.

EEPROM is external as the nano eeprom can be a bit weird and I don't have a Nano every to test on.

2 buttons are the position adjuster buttons for setting up exit positions.

DCC in bottom left, as DCC is alternating square wave connect either way round.

MS1 - MS3 headers allow a change of steps. It is set for 1/8 steps as that was how the original system worked so the stepper should be strong enough.
Hall sensor connection. I've labelled the pins in the photo so just match them up with the hall sensor you have, I think the one you have is a 3 pin. If it's 4 pin like mine just connect the digital output (D0). A0 can be left disconnected.

Finally stepper motor connection.
When the board first starts it should seek to index in a clockwise direction. If it goes anti clockwise turn the stepper motor connector in the opposite direction (pin order). Always make sure everything is turned off when changing the stepper motor connections as a spike can mess up the motor driver.
I have included the A4988 driver, however the driver you have is a straight swap, just make sure you get the power pin correct.
So how does it work.

There are two sketches attached.
pecoTurntableV2 is the sketch you need to run the system and hopefully should work 1st time.

nanoSteppertestV1 is a test sketch.
The stepper will move backwards and forwards
Sending a DCC command should show the accessory details in the Serial monitor.
Pressing buttons should register in the serial monitor
Triggering the hall sensor should also give a value in the Serial monitor.
WARNING As regards the Hall Sensor. Try to make sure this is between track positions NOT at an exit position. The turntable needs to sweep though it to index and will then find it's target position.

Now back to the pecoTurnTableV2 sketch

The first thing you need to do is configure the sketch.

Line 43 #define
NUMTRACKS
8

This value needs to be changed to the number of tracks you have. A track is defined as a turntable position that has an exit at each end. If you are only using 1 end of a track it still counts as a track.
By default it is set to 8 as that was how it was tested, values must be between 1 and 40.
Once you have defined the NUMTRACKS you then need to enter the DCC Accessory addresses in line 45.
Each track has it's own Accessory address
Lines 47-48 have an example as if only 3 tracks in use.
Addresses can be anything the DCC controller can send, I just entered a range of values for testing.
Line 54 

#define 
STEPPERSPEED 
8000 

The higher the value the slower the stepper will move however too slow and you may start to see the steps in the movement.
Lines 55 and 56 can have values swapped if motor direction is reversed, I would tend to swap the motor lead round instead.
Line 57 

#define 
STEPSPERROTATION 
3200


Although at 1/8 steps there are 1600 steps on a Nema 17. This has to be multiplied by 2 as to make the locations more accurate I divide the step between it's HIGH pin and LOW pin so the value at 1/8 becomes 3200.
This value can be changed if you went to 1/4 steps.

Once all that is done the system will configure the EEPROM on start up for the number of tracks you have chosen.
Setting track positions.
By default all tracks will be set to 100 and the opposite end of 1700

When you first start the system there will be a delay of about 1.5 secs while the system settles down.

Once that's done you can send the command to the turntable to move.
So in my example Address 100 direction 1 goes to position 100 while direction 0 goes to the 180 degree opposite of 1700.

The first movement will always be clockwise (if it is not stepper motor cable is wrong way round). The turntable will move until it passes it's index point, once indexed it will then proceed to it's destination.
After indexing the turntable will choose the shortest route between track positions.

Once the turntable has moved you can use the clockwise and anti clockwise adjusters. These manually move the turntable to the position of choice. As soon as you release the button that new location is stored, at the same time the opposite end location is also changed to exactly 180 degrees opposite. After a couple of seconds as soon as nothing is moving on the turntable the eeprom will be updated and the new positions will be stored for when the system next starts up.
So work through your address and set all the positions and it should be ready to go.

If I've missed anything let me know. I will leave my test bed in place for a bit in case there are any issues as it's hard to test without a turntable, I just made a dummy rig to simulate it and it was a bit wobbly at time.

Have fun, hope to get it in the post tomorrow.

Simon
