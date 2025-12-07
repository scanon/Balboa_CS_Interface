
#include "Balboa_CS_Interface.h"


byte BalboaInterface::clockPin;
byte BalboaInterface::displayPin;
byte BalboaInterface::tempPin;
byte BalboaInterface::lightPin;

bool BalboaInterface::displayDataBufferOverflow;
unsigned long BalboaInterface::clockInterruptTime;
int  BalboaInterface::clockBitCounter;
byte BalboaInterface::displayDataBuffer[displayDataBufferSize];
byte BalboaInterface::dataIndex;
volatile bool displayReady = false;
unsigned long lastUpdateTime;
unsigned long nextActionTime;

BalboaInterface::BalboaInterface(byte setClockPin, byte setDisplayPin, byte setTempPin, byte setLightPin) {
      clockPin = setClockPin;
      displayPin = setDisplayPin;
      tempPin = setTempPin;
      lightPin = setLightPin;
}

void BalboaInterface::begin() {
      pinMode(clockPin, INPUT);
      pinMode(displayPin, INPUT);
      pinMode(tempPin, OUTPUT);
      pinMode(lightPin, OUTPUT);
      digitalWrite(tempPin,LOW);
      digitalWrite(lightPin,LOW);
      attachInterrupt(digitalPinToInterrupt(clockPin), clockPinInterrupt, CHANGE);
      manualOverride = true;
      starting = false;
      startTime = 0;
      setMode = false;
      setTemperature = 0.0;
      desiredTemperature = 0.0;
      prevSetTemperature = 0.0;
      currentMode = MODE_UNKNOWN;
      desiredMode = MODE_UNKNOWN;
 }

void BalboaInterface::stop() {
      detachInterrupt(digitalPinToInterrupt(clockPin));
}

bool BalboaInterface::loop() {
      if (debugBalboa) {
            printDebug();
            debugBalboa = false;
      }
      unsigned long deltaPress = millis() - buttonPressPrev;

      if (displayReady) {
		// Decode data onces available
		decodeDisplayData();
	}
      processDisplay();
      if (setTemperature > 0.0 && desiredTemperature == 0.0) {
            // Initialize Temps
            desiredTemperature = setTemperature;
      }

      // If starting hold off on anything else
      if (inButtonPress) {
            if (deltaPress > buttonDuration) {
                  digitalWrite(tempPin,LOW);
                  digitalWrite(lightPin,LOW);
                  inButtonPress = false;
            }
            else {
                  // Don't process any other requests while in a button press
                  return true;
            }
      }

      if (starting) {
            if (millis()-startTime < startupDuration)
                  return true;  // Stil waiting
            else {
                  starting = false; //finished
                  Serial.println("Finished Spa Startup");
            }

      }
      else if (manualOverride) {
            return true;
      }
      else if (millis() < nextActionTime)
            return true;
      else if (setMode && exitSetMode) {
            // Waiting to exit from setMode
            return true;
      }
      else if (pressTemp && deltaPress > delayPressDuration) {
            Serial.println("Temp Button Pressed");
            digitalWrite(tempPin,HIGH);
            inButtonPress = true;
            buttonPressPrev = millis();
            pressTemp = false;
            if (!setMode)
                  enterSetMode = true;
      }
      else if (pressLight && deltaPress > delayPressDuration) {
            Serial.println("Light Button Pressed");
            digitalWrite(lightPin,HIGH);
            inButtonPress = true;
            buttonPressPrev = millis();
            pressLight = false;
      }
      else if (updateMode()) {
            return true;
      }
      else if (updateTemp()) {
            return true;
      }

      return true;	
}
	
void BalboaInterface::decodeDisplayData() {

	int LCD_segment_1 = 0;
	int LCD_segment_2 = 0;
	int LCD_segment_3 = 0;

      LCD_display = "";

      for (int x = 0; x <= displayDataBits; x++) {

            if ( x <= 6 ) {
                  LCD_segment_1 <<= 1;
                  if (displayDataBuffer[x] == 1){
                        LCD_segment_1 |= 1;
                  }
                  else LCD_segment_1 |= 0;
            }
            else if (x > 6 && x <= 13) {
                  LCD_segment_2 <<= 1;
                  if ( displayDataBuffer[x] == 1){
                        LCD_segment_2 |= 1;
                  }
                  else LCD_segment_2 |= 0;
            }
            else if (x > 13 && x <= 20) {
                  LCD_segment_3 <<= 1;
                  if ( displayDataBuffer[x] == 1){
                        LCD_segment_3 |= 1;
                  }
                  else LCD_segment_3 |= 0;
            }

      }
      LCD_display_1 = lockup_LCD_character(LCD_segment_1 & B0110000);
      LCD_display_2 = lockup_LCD_character(LCD_segment_2);
      LCD_display_3 = lockup_LCD_character(LCD_segment_3);
      // There are some other indicators buried in these to decode.
      otherBits = LCD_segment_1 & B0001111;
      // Remove the space at the beginning
      if (LCD_display_1 != " ")
            LCD_display = LCD_display_1 + LCD_display_2 + LCD_display_3;
      else
            LCD_display = LCD_display_2 + LCD_display_3;
      displayReady = false;
      attachInterrupt(digitalPinToInterrupt(clockPin), clockPinInterrupt, CHANGE);
}

void BalboaInterface::processDisplay() {
      unsigned long deltaBlank = millis() - blankStartTime;
      // The last blink was long enough to indicate no longer in set mode
      if (setMode && (deltaBlank > blinkInterval*2)) {
            Serial.println("Exiting Set Mode");
            setMode = false;
            exitSetMode = false;
      }
      if (LCD_display == prevLCD_display)
            return;
      Serial.print("Display: ");
      Serial.println(LCD_display);
      prevLCD_display = LCD_display;
      int displayInt = LCD_display.toInt();

      if (LCD_display == "--") {
            // Boot
            starting = true;
            startTime = millis();
      }
      else if (LCD_display == "  ") {
            Serial.println("Set Mode");
            // Blank indicates setup mode
            if (!enterSetMode) {
                  // Top-side controller override
                  manualOverride = true;
            }
            setMode = true;
            blankStartTime = millis();
      }
      else if (LCD_display == "5t") {
            // It cycles from St -> Ec -> SL
            Serial.println("In Standard Mode");
            currentMode = MODE_ST;
            setMode = false;
            if (desiredMode == MODE_UNKNOWN)
                  desiredMode = MODE_SL;
      }
      else if (LCD_display == "Ec") {
            Serial.println("In Econ Mode");
            currentMode = MODE_EC;
            setMode = false;
            if (desiredMode == MODE_UNKNOWN)
                  desiredMode = MODE_ST;
      }
      else if (LCD_display == "5L") {
            Serial.println("In Sleep Mode");
            currentMode = MODE_SL;
            setMode = false;
            if (desiredMode == MODE_UNKNOWN)
                  desiredMode = MODE_EC;
      }
      else if (displayInt >= min_temp_f && displayInt <= max_temp_f) {
            // Temperature is shown
            if (setMode) {
                  // Avoid reading the water temperature as the set
                  if (deltaBlank <= 3*blinkInterval/2)
                        setTemperature = float(displayInt);
            }
            else
                  waterTemperature = float(displayInt);
      }
      else if (displayInt > 0) {
            Serial.print("Code: ");
            Serial.println(LCD_display);

      }
      else {
            Serial.print("Unknown display value: ");
            Serial.println(LCD_display);
      }
}

bool BalboaInterface::updateMode() {
      if (millis() - lastUpdateTime < 2000)
            return true;
      if (currentMode == MODE_UNKNOWN || currentMode != desiredMode) {
            Serial.println("Updating Mode");
            if (setMode)
                  pressLight = true;
            else {
                  pressTemp = true;
            }
            lastUpdateTime = millis();
            return true;
      }
      // This indicates that the mode is known and in the desired state
      return false;
}

bool BalboaInterface::updateTemp() {
      // We just entered setMode.  Wait a bit.
      if (millis() - lastUpdateTime < 2000 || currentMode != MODE_ST)
            return true;
      if (setTemperature == 0.0 || setTemperature != desiredTemperature) {
            Serial.println("Updating temp");
            if (setMode) {
                  float delta = setTemperature - prevSetTemperature;
                  float deltaDesired = desiredTemperature - setTemperature;
                  if (prevSetTemperature == 0.0 || delta * deltaDesired > 0.0) {
                        pressTemp = true;
                        prevSetTemperature = setTemperature;
                        // Give it a second to respond
                        nextActionTime = millis() + 1000;
                        // We will use this to figure out the direction
                  } else {
                        // Going the wrong direction.  Wait to exit set and
                        // start over
                        exitSetMode = true;
                  }
            }
            else {
                  // Enter set Mode
                  lastUpdateTime = millis();
                  pressTemp = true;
                  prevSetTemperature = 0.0;
            }
            return true;
      }
      return false;
}

void BalboaInterface::printDebug() {
      Serial.print("setMode: ");
      Serial.println(setMode);
      Serial.print("Blink Time: ");
      Serial.println(millis() - blankStartTime);
      Serial.print("Display: ");
      Serial.println(LCD_display);
      Serial.print("Set Temp: ");
      Serial.println(setTemperature);
      Serial.print("desired Temp: ");
      Serial.println(desiredTemperature);
      Serial.print("Prev Set Temp: ");
      Serial.println(prevSetTemperature);
}

 ICACHE_RAM_ATTR void BalboaInterface::clockPinInterrupt() {
     if (!displayReady) {
            if ((micros() - clockInterruptTime) >= durationNewCycle ) {             // New cycle detected
                  dataIndex = 0;
                  clockBitCounter = 0;
                  displayReady = false;
            }
            clockInterruptTime = micros();

            if (digitalRead(clockPin) == HIGH) {
                  // Read display data

                  if ( clockBitCounter <= displayDataBits ) {
                        displayDataBuffer[dataIndex] = digitalRead(displayPin);
                        dataIndex++;
                  }
                  else if ( clockBitCounter > displayDataBits ){
                        displayDataBufferOverflow  = true;
                  }

                 clockBitCounter++;
                 if (clockBitCounter == displayDataBits) {
                        displayReady = true;
                        detachInterrupt(digitalPinToInterrupt(clockPin));
                  }
           }
      }
}

String BalboaInterface::lockup_LCD_character(int LCD_character) {

      switch (LCD_character) {
            case B0000000: return " ";  break;
            case B1111110: return "0";  break;
            case B0110000: return "1";  break;
            case B1101101: return "2";  break;
            case B1111001: return "3";  break;
            case B0110011: return "4";  break;
            case B1011011: return "5";  break;
            case B1011111: return "6";  break;
            case B1110000: return "7";  break;
            case B1111111: return "8";  break;
            case B1110011: return "9";  break;
            case B1110111: return "A";  break;
            // case B0011111: return "B";  break;
            case B1001110: return "C";  break;
            // case B0111101: return "D";  break;
            case B1001111: return "E";  break;
            // case B1000111: return "F";  break;
            case B1011110: return "G";  break;
            case B0110111: return "H";  break;
            // case B0000110: return "I";  break;
            case B0111100: return "J";  break;
            // case B1010111: return "K";  break;
            case B0001110: return "L";  break;
            case B1010100: return "M";  break;
            case B1110110: return "N";  break;
            // case B1111110: return "O";  break;
            // case B1100111: return "P";  break;
            case B1101011: return "Q";  break;
            case B1100110: return "R";  break;
            // case B1011011: return "S";  break;
            // case B0001111: return "T";  break;
            case B0111110: return "U";  break;
            // case B0111110: return "V";  break;
            case B0101010: return "W";  break;
            // case B0110111: return "X";  break;
            // case B0111011: return "Y";  break;
            // case B1101101: return "Z";  break;
            case B1111101: return "a";  break;
            case B0011111: return "b";  break;
            case B0001101: return "c";  break;
            case B0111101: return "d";  break;
            case B1101111: return "e";  break;
            case B1000111: return "f";  break;
            // case B1111011: return "g";  break;
            case B0010111: return "h";  break;
            case B0000100: return "i";  break;
            case B0000001: return "j";  break;
            case B1010111: return "k";  break;
            case B0000110: return "l";  break;
            case B0010100: return "m";  break;
            case B0010101: return "n";  break;
            case B0011101: return "o";  break;
            case B1100111: return "p";  break;
            //  case B1110011: return "q";  break;
            case B0000101: return "r";  break;
            // case B1011011: return "s";  break;
            case B0001111: return "t";  break;
            case B0011100: return "u";  break;
            // case B0011100: return "v";  break;
            // case B0010100: return "w";  break;
            // case B0110111: return "x";  break;
            case B0111011: return "y";  break;
            default:       return "-";  break; // Error condition, displays vertical bars
      }
}

