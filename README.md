# Balboa-CS6100 with panel VL700S

This projects provides a library for use on an ESP8266 microcontroller to control a Balboa CS6100 Spa control system.

## Balboa CS6100 Background and Operations

The Balboa CS6100 is a circa 2007 Spa controller.  It was used on the Cal Spas Victory line.
The controller uses a top-side controller that features four buttons (Temperature, Lights, Jets, Option), a 3 digit 7 segment display and two status lights.  The top-side controller connects to the control board via an eigh conductor flat serial cable with an RJ45
connector.  The control board has a second RJ45 connection that could be used with
an optional IR remote.

To toggle the mode between three modes (Sleep, Economy, and Standard) you press the temperature
button followed by the light button.  Doing this repeatedly will cycle through the modes.  The
temperature is adjusted by pressing the temperature button to enter a set mode, then repeatedly
pressing the temperature button to increment or decrement the set point.  The direction of change
(increasing or decreasing) switches each time you enter the set mode.  So when adjusting the temperature
you must first confirm if the direction of change is what you desire.  If it isn't you must
wait several seconds for it to exit set mode, then repeat the process.

Images of the top-side controller and Spa control system are shown below.

<img src="./extras/docs/Balboa-Topside.png" width="265">

<img src="./extras/docs/CS6100.jpeg">

## Software
### version 1.0
- Basic functionality to read and control a **Balboa_CS** class Spa controller.  This currently includes one example that integrates with Home Assistant.

## Brief Project History and Lessons Learned

This project was my first attempt at DIY home automation using a microcontroller.  Not surprsingly there were several false starts and mistakes along the way.  I was greatly aided by previous work
on similar Spa controllers (see Acknowledgements).  I thought it would be useful to describe a few of the
mistakes I made along the way for others to learn from.


I discovered that there is a lot of variation in interface to Spa controllers even from the same manufacturer.  This led to several failed atempts.  For example, some modern Balboa controllers use an RS-486 protocol.  The GS series is very similar in operations to the CS series but the pins differ and how controll signals are sent is completely different.  Ultimatley I discovered the control signals are simply a one to one mapping between the buttons and a line.

While idnetifying the pins I managed to reverse one of the button lines with ground.  This should have been obviouys since the trace was inverted but becuase the buttons lines are typically at ground, this gave reasonle traces for everything except the swapped button.  I eventually purchased a very cheap
oscilliscope that enabled me to identify the different lines.

Another issue that took some time for me to figure out was how to isolate the top-side controller from the microcontroller circuit for the button control lines.  Initiially when my device was connected, the top-side controller buttons would be disabled.  I eventually realized they were being grounded out and adding a diode to the cicruit solved the issue.

Maintaining a representation of the state in the program is a bit challenging and is still a work
in progress.  The det mode is indicated by blinking the temperature.  This requires some logic to
detect the blinking and detecting when it has exited the set mode.  Detecting and responding to the
direction of temperature is also tricky.  The pgoram needs to initiate a button press and then 
determine if the direction is aligned with the desired change.  If it isn't, it needs to exit the 
set mode.  Another compolication is the account for delays in the response to button presses.

## RJ45 pins

The Top Side controller connects via an RJ45.  THe pins correspond to power, ground, display signals and a line for each of the four buttons.


<img src="./extras/docs/RJ45.jpg" width="200">

| PIN           | Description             |
| ------------- | ------------------------|
| PIN 1         | Temp Button             |
| PIN 2         | Option Button           |
| PIN 3         | Clock                   |
| PIN 4         | Display data            |
| PIN 5         | GND                     |
| PIN 6         | Jets                    |
| PIN 7         | Light Button            |
| PIN 8         | 5 VDC                   |

## Measurements

The clock signal provides a reference for the display which has a pulese for each segment of the
sven segment display.  The first digit which can only display a 1 and embeeds some other information
in the unused bits.  Those bits haven't been fully identified but the oxidizer.  The clock and
display are 5V so they must be lowered with a voltage divider before being sent to the ESP.

A trace of the clock signal is shown here.

<img src="./extras/measurements/clock.png">

A trace of the display singal for a 100 degrees Farenhight is shown here.

<img src="./extras/measurements/display-100.png">

A trace of the signal for a button press is shown here.  It roughly a second in duration at around 5V.
I suspect this is some type of capacitive discharge since the signal's duration isn't influenced by how long the button is held down.  I found that a 5V pulse of 0.5 seconds was sufficient.

<img src="./extras/measurements/button-press.png">

## Wiring

The circuitry was heavily inspired by the one design by Magnus.  The main difference between them
is Magnus fed the top-side controller control lines through an OR-gate.  I instead isolated the top-side buttons with a diode.  Many of the other elements are the same.  A photocoupler is used to isolate
the 5V controller supplied postiive from the 3.3V ESP lines.  Currently only temperature and light buttons are implemented since this is what is required to control the mode and temperature.  Remotely enabling the Jets seemed unneccesary.

<img src="./extras/Wiring-Sketch.png" width="557">


## Acknowledgements

This project could not have been achieved without the great work of Magnus Persson.  While the CS
model differs in several ways from the GS series, the repo provided important background
information that helped me tremendously in getting started.  I was able to reuse major chunks
of Magnus's repo.

## References
- https://github.com/NickB1/OpenSpa/blob/master/documents/Balboa/Balboa_Display_Measurements.pdf
- https://www.olivierhill.ca/archives/72-The-Internet-of-Spas.html
- https://create.arduino.cc/projecthub/meljr/7-segment-led-displays-102-using-a-shift-register-6b6976
- GL2000 Series https://github.com/netmindz/balboa_GL_ML_spa_control
- BP Series https://github.com/ccutrer/balboa_worldwide_app
- GS523SZ https://github.com/Shuraxxx/-Balboa-GS523SZ-with-panel-VL801D-DeluxeSerie--MQTT

## Disclaimer

This project and code are for educational and informational purposes. It may contain bugs or incomplete features, and is provided "as is" without any express or implied warranties. Use at your own risk. The authors and contributors assume no responsibility or liability for any damages, losses, or issues that may arise from its use.
