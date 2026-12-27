
#define EEPROMCHECKVALUE 200  //lets system know this eeprom has been set up correctly
void eepromGetData() {        //This gets the data from eeprom if it exists
  int q = 0;
  byte readByte;
  byte eepromTracks = 0;             //stores the number of tracks reported in eeprom
  for (q = 0; q < NUMTRACKS; q++) {  //set up the default positions in case no data has been stored.
    trackLocations[q][0] = 100;
    trackLocations[q][1] = (stepsPerRotation / 2) + 100;
  }
  if (NUMTRACKS < 1 || NUMTRACKS > 40) {  //limit of 50 due to eeprom restrictions..and that is more than enough tracks
    Serial.println("Invalid NUMTRACKS definition");
    Serial.println("SYSTEM STOPPED");
    q = 0;
    while (q < 1) {
      //endless loop stops program
    }
  } else {  //all is well so check eeprom
    //first check for valid EEPROM code
    EEPROMRead(disk1, 0, 1);    //Read from disk1 starting at an address and read 1 byte of data
    while (Wire.available()) {  // slave may send less than requested
      readByte = Wire.read();
      Serial.println(readByte);
    }
    if (readByte == EEPROMCHECKVALUE) {
      Serial.println("Found EEPROM Data");
      EEPROMRead(disk1, 1, 1);    //Read from disk1 starting at an address and read 1 byte of data
      while (Wire.available()) {  // slave may send less than requested
        eepromTracks = Wire.read();
        Serial.println(eepromTracks);
      }
      //no check the eeprom has a valid eepromTracks
      if (eepromTracks != NUMTRACKS) {
        Serial.println("Incorrect number of tracks in eeprom");
        createEEPROMData();  //create valid data set
      } else {
        Serial.println("Valid EEPROM");
        readEEPROMData();
      }
    } else {
      Serial.println("No EEPROM Data");
      createEEPROMData();
    }
  }
}

//sets up the default eeprom data
void createEEPROMData() {
  int q = 0;
  Serial.println("Creating EEPROM data set");
  //work through the position array starting with an offset of 2. Each position requires 2 bytes so 4 bytes per track.
  for (q = 0; q < NUMTRACKS; q++) {
    Serial.print(trackLocations[q][0]);
    Serial.print(" : ");
    Serial.print(trackLocations[q][0] >> 8);
    EEPROMWrite(disk1, (q * 4) + 2, trackLocations[q][0] >> 8);

    Serial.print(" : ");
    Serial.println(byte(trackLocations[q][0]));
    EEPROMWrite(disk1, (q * 4) + 1 + 2, trackLocations[q][0]);

    Serial.print(trackLocations[q][1]);
    Serial.print(" : ");
    Serial.print(trackLocations[q][1] >> 8);
    EEPROMWrite(disk1, (q * 4) + 2 + 2, trackLocations[q][1] >> 8);

    Serial.print(" : ");
    Serial.println(byte(trackLocations[q][1]));
    EEPROMWrite(disk1, (q * 4) + 3 + 2, trackLocations[q][1]);
  }
  //now put the first two bytes in
  EEPROMWrite(disk1, 0, EEPROMCHECKVALUE);
  EEPROMWrite(disk1, 1, NUMTRACKS);
  Serial.println("EEPROM data set created");
}

void eepromUpdate() {
  int q = 0;
  if (updateEeprom == 1 && moveInprogress == 0) {        //don't update during move as it will cause turntable to slow down due to write time
    if (currentMillis - eepromMillis >= eepromTimer) {  //if time period has passed
      for (q = 0; q < NUMTRACKS; q++) {
        Serial.print(trackLocations[q][0]);
        Serial.print(" : ");
        Serial.print(trackLocations[q][0] >> 8);
        EEPROMWrite(disk1, (q * 4) + 2, trackLocations[q][0] >> 8);

        Serial.print(" : ");
        Serial.println(byte(trackLocations[q][0]));
        EEPROMWrite(disk1, (q * 4) + 1 + 2, trackLocations[q][0]);

        Serial.print(trackLocations[q][1]);
        Serial.print(" : ");
        Serial.print(trackLocations[q][1] >> 8);
        EEPROMWrite(disk1, (q * 4) + 2 + 2, trackLocations[q][1] >> 8);

        Serial.print(" : ");
        Serial.println(byte(trackLocations[q][1]));
        EEPROMWrite(disk1, (q * 4) + 3 + 2, trackLocations[q][1]);
      }
      updateEeprom = 0;
    }
  }
}

//reads the eeprom data and updates trackLocations array
void readEEPROMData() {
  int q = 0;
  int w = 0;
  int readPos = 0;
  byte receivedBytes[4];
  Serial.println("Reading EEPROM data");
  for (q = 0; q < NUMTRACKS; q++) {
    w = 0;
    readPos = (q * 4) + 2;
    Serial.println(readPos);
    EEPROMRead(disk1, readPos, 4);  //get the data 4 bytes at a time
    while (Wire.available()) {      // slave may send less than requested
      receivedBytes[w] = Wire.read();
      Serial.print(receivedBytes[w]);
      Serial.print(" : ");
      w++;
    }
    Serial.println(" - ");
    trackLocations[q][0] = (receivedBytes[0] * 256) + receivedBytes[1];
    trackLocations[q][1] = (receivedBytes[2] * 256) + receivedBytes[3];
    Serial.print(trackLocations[q][0]);
    Serial.print(" : ");
    Serial.println(trackLocations[q][1]);
  }
  Serial.println("EEPROM data read");
}

//function to get data from eeprom
//returns 1 for good command, 0 for error
int EEPROMRead(int disk, int startdatareadaddress, int numbytes) {  //numbytes cannot be bigger than 32
  if (numbytes < 33) {
    Wire.beginTransmission(disk1);
    //splits the address into 2 bytes for transmission
    Wire.write(startdatareadaddress >> 8);    // MSBthese two lines make sure the address gets sent correctly
    Wire.write(startdatareadaddress & 0xFF);  // LSB
    Wire.endTransmission();
    Wire.requestFrom(disk, numbytes);  // request bytes from slave device
    return 1;
  } else {
    Serial.println("EEPROM Read error, too many bytes requested");
    return 0;
  }
}

//this function writes to an eeprom and location with some passed data.
void EEPROMWrite(int disk, int eepromaddress, byte eepromdata) {
  Wire.beginTransmission(disk);
  Wire.write((eepromaddress >> 8));    // MSBthese two lines make sure the address gets sent correctly
  Wire.write((eepromaddress & 0xFF));  // LSB
  Wire.write(eepromdata);              //data
  Wire.endTransmission();
  delay(10);  //required to give it time to write
}

//I2C scanner used on start up to mkake sure eeprom is alive and well
void scani2c() {
  byte error, address;
  int nDevices = 0;

  Serial.println("Scanning...");

  for (byte address = 1; address < 127; ++address) {
    // The i2c_scanner uses the return value of
    // the Wire.endTransmission to see if
    // a device did acknowledge to the address.
    Wire.beginTransmission(address);
    byte error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("I2C device found at address 0x");
      if (address < 16) {
        Serial.print("0");
      }
      Serial.print(address, HEX);
      Serial.println("  !");

      ++nDevices;
    } else if (error == 4) {
      Serial.print("Unknown error at address 0x");
      if (address < 16) {
        Serial.print("0");
      }
      Serial.println(address, HEX);
    }
  }
  if (nDevices == 0) {
    Serial.println("No I2C devices found\n");
  } else {
    Serial.println("done\n");
  }
}