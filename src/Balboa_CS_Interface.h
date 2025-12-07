
#ifndef Balboa_CS_Interface_h
#define Balboa_CS_Interface_h

#include <Arduino.h>


const byte displayDataBufferSize       		= 40;		// Size of display data buffer
const byte displayDataBits             		= 21;       // 0-38 bits length of display data within a cycle
const unsigned long exitSetModeDuration     = 3000;     // Setup exits after 3 seconds
const unsigned int durationNewCycle    		= 5000;		// How many microsecounds to detect new cycle if no interrupt occurs
const unsigned long buttonPressTimerMillis  = 500;  	// Timer in milliseconds between update temperature button presses
const unsigned long buttonDuration          = 200;      // Duration of postive voltage for press
const unsigned long delayPressDuration      = 1000;     // Wait a second between button presses
const unsigned long startupDuration         = 1000;   // Delay to allow for startup 2 minutes
const unsigned long blinkInterval           = 500;      // A blink last about 0.5 second
const float max_temp_f                      = 104.0;
const float min_temp_f                      = 80.0;

typedef enum {
	MODE_UNKNOWN,
	MODE_EC,
	MODE_SL,
	MODE_ST
} mode_state_t;

class BalboaInterface {

  public:
	
	BalboaInterface(byte setClockPin, byte setDisplayPin, byte setTempPin, byte setLightPin);
	
	// Interface control
	void begin();						           	// Initializes the stream output to Serial by default
    bool loop();                                    // Returns true if valid data is available
    void stop();                                    // Disables the clock hardware interrupt
    void resetStatus();                             // Resets the state of all status components as changed for sketches to get the current status	
	void updateTemperature(float Temperature);		// Function to set the water temperature 	

	// Status tracking
	float waterTemperature;                			// Water temperatur
	float setTemperature;                			// The current set temperature
	float desiredTemperature;						// The requested set temperature
	String LCD_display;								// The text shown on display
	bool pressTemp;
	bool pressLight;
	bool manualOverride;
	bool starting;
	static bool displayDataBufferOverflow;
	int otherBits;
	mode_state_t currentMode;
	mode_state_t desiredMode;
	bool debugBalboa;
	

  private:
	
	static void clockPinInterrupt();
	void decodeDisplayData();
	void processDisplay();
	String lockup_LCD_character(int LCD_character);
	bool updateMode();
	bool updateTemp();
	void printDebug();
	bool exitSetMode;
	String LCD_display_1;
	String LCD_display_2;
	String LCD_display_3;
	String prevLCD_display;
	float prevSetTemperature;
	static byte displayDataBuffer[displayDataBufferSize]; 	// Array of display data measurements
	static unsigned long clockInterruptTime;
	unsigned long startTime;
	static int clockBitCounter;               		 // Counter of pulses within a cycle
	static byte dataIndex; 									
	static byte clockPin;
    static byte displayPin;
    static byte tempPin;
	static byte lightPin;

	int updateTempDirection;
	int updateTempButtonPresses;
	unsigned long buttonPressPrev;

	bool enterSetMode;
	bool setMode;
	bool inButtonPress;
	unsigned long blankStartTime;
};

#endif  // Balboa_CS_Interface_h
