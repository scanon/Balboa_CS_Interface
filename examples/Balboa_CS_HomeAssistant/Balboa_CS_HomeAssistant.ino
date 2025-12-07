  /*
 *    
 *    Main board: Wemos D1 mini - esp8266
 *  
 *    SPA display controller for Balboa system CS6100 
 *    
 */
    

#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>  
#include <ElegantOTA.h>                  // https://github.com/ayushsharma82/ElegantOTA
#include <ArduinoHA.h>                  // https://github.com/dawidchyrzynski/arduino-home-assistant
#include <Balboa_CS_Interface.h>        // https://github.com/scanon/Balboa-CS

#define setClockPin D1
#define setDisplayPin  D2
#define setTempPin D5
#define setLightPin D6

//Constants
const char *wifi_ssid                    = "";          // WiFi SSID
const char *wifi_pwd                     = "";          // WiFi Password 
const char *wifi_hostname                = "SPA";
const char* mqtt_server                  = "";           // MQTT Boker IP, your home MQTT server eg Mosquitto on RPi, or some public MQTT
const int mqtt_port                      = 1883;        // MQTT Broker PORT, default is 1883 but can be anything.
const char *mqtt_user                    = "";          // MQTT Broker User Name
const char *mqtt_pwd                     = "";          // MQTT Broker Password 

//Globals 
bool debug                               = true;    // If true activate debug values to write to serial port

const unsigned long ReportTimerMillis    = 10000;   // Timer in milliseconds to report mqtt topics 
unsigned long ReportTimerPrevMillis      = 0;       // Store previous millis

byte mac[] = {0x00, 0x10, 0xFA, 0x6E, 0x32, 0x4A};  // Leave this value, unless you own multiple hot tubs


// MQTT Constants
const char* mqtt_Subscribe_write_topic      = "SPA/Write"; 
const char* mqtt_Subscribe_updateTemp_topic = "SPA/UpdateTemp";

//Initialize components
WiFiClient espClient;                                           // Setup WiFi client definition WiFi
HADevice device(mac, sizeof(mac));
HAMqtt mqtt(espClient, device, 30);
BalboaInterface Balboa(setClockPin, setDisplayPin, setTempPin, setLightPin);   // Setup Balboa interface 
ESP8266WebServer server(80);

HASensor display("Display");
HASensor mode("Mode");
HASensorNumber waterTemp("waterTemp", HANumber::PrecisionP1);
HABinarySensor manual("Manual");
HAButton debugButton("Debug");
HAButton autoButton("Auto");
HASelect modeSelect("modeSelect");

void onSelectCommand(int8_t index, HASelect* sender)
{
    switch (index) {
    case 0:
        Balboa.desiredMode = MODE_EC;
        break;

    case 1:
        Balboa.desiredMode = MODE_ST;
        break;

    case 2:
        Balboa.desiredMode = MODE_SL;
        break;

    default:
        // unknown option
        return;
    }

    sender->setState(index); // report the selected option back to the HA panel

    // it may return null
    if (sender->getCurrentOption()) {
        Serial.print("Current option: ");
        Serial.println(sender->getCurrentOption());
    }
}


HAHVAC hvac(
  "temp",
  HAHVAC::TargetTemperatureFeature | HAHVAC::PowerFeature | HAHVAC::ModesFeature

);

void onTargetTemperatureCommand(HANumeric temperature, HAHVAC* sender) {
    float temperatureFloat = temperature.toFloat();

    Serial.print("Target temperature: ");
    Serial.println(temperatureFloat);

    Balboa.desiredTemperature = temperatureFloat;

    sender->setTargetTemperature(temperature); // report target temperature back to the HA panel
}

 
/**************************************************************************/
/* Setup                                                                  */
/**************************************************************************/

void setup() {
  
  if (debug) { Serial.begin(115200); Serial.println("Welcome to SPA - Balboa system CS6100");}
  setup_wifi();
  setup_HA();
//   Serial.begin(115200);
  Balboa.begin();
  Balboa.desiredTemperature = 0.0;

  server.on("/", []() {
    server.send(200, "text/plain", "Hi! I am ESP8266.");
  });
  
  ElegantOTA.begin(&server);    // Start ElegantOTA
  server.begin();
  if (debug) { Serial.println("HTTP server started"); }

}


/**************************************************************************/
/* Setup WiFi connection                                                  */
/**************************************************************************/

void setup_wifi() {

    /*  WiFi status return values and meaning 
        WL_IDLE_STATUS      = 0,
        WL_NO_SSID_AVAIL    = 1,
        WL_SCAN_COMPLETED   = 2,
        WL_CONNECTED        = 3,
        WL_CONNECT_FAILED   = 4,
        WL_CONNECTION_LOST  = 5,
        WL_WRONG_PASSWORD   = 6,
        WL_DISCONNECTED     = 7 */
  
    if (debug){ Serial.print("WiFi.status(): "); Serial.println(WiFi.status()); }
    
    int WiFi_retry_counter = 0;
    WiFi.mode(WIFI_STA);
    WiFi.hostname(wifi_hostname);
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
    WiFi.begin(wifi_ssid, wifi_pwd);
    
    // Loop until reconnected or max retry then restart
    while (WiFi.status() != WL_CONNECTED){
        WiFi_retry_counter ++;
        if (WiFi_retry_counter == 30) {ESP.restart();}  
        if (debug){ Serial.print("WiFi.status(): "); Serial.print(WiFi.status()); 
                    Serial.print("   WiFi retry: "); Serial.println(WiFi_retry_counter); } 
        delay(1000);
    }
    
    if (debug){ Serial.print("WiFi connected: ");Serial.println(WiFi.localIP());}

}

void onPowerCommand(bool state, HAHVAC* sender) {
  if (state) {
    Serial.println("Power on");
  } else {
    Serial.println("Power off");
    Balboa.desiredMode = MODE_SL;
  }
}

void onModeCommand(HAHVAC::Mode mode, HAHVAC* sender) {
    Serial.print("Mode: ");
    if (mode == HAHVAC::OffMode) {
        Serial.println("off (Sleep)");
        Balboa.desiredMode = MODE_SL;
    } else if (mode == HAHVAC::CoolMode) {
        Serial.println("cool (Econ)");
        Balboa.desiredMode = MODE_EC;
    } else if (mode == HAHVAC::HeatMode) {
        Serial.println("heat (Standard)");
        Balboa.desiredMode = MODE_ST;
    }

    sender->setMode(mode); // report mode back to the HA panel
}


void setup_HA() {
    device.setName("Hottub");
    device.setSoftwareVersion("1.0");
    device.setManufacturer("Balboa");
    device.setModel("CS6100");

    waterTemp.setUnitOfMeasurement("°F");
    waterTemp.setDeviceClass("temperature");
    waterTemp.setName("Water temperature");

    display.setName("Display");
    manual.setName("Manual");
    mode.setName("Current Mode");
    
    debugButton.setName("Debug");
    debugButton.onCommand(onButtonPress);

    autoButton.setName("Auto");
    autoButton.onCommand(onButtonPress);

        // set available options
    modeSelect.setOptions("Econ;Standard;Sleep");
    modeSelect.onCommand(onSelectCommand);

    modeSelect.setIcon("mdi:knob");
    modeSelect.setName("Mode Select");

    // configure HVAC (optional)
    hvac.setName("Temp");
    hvac.setMinTemp(80);
    hvac.setMaxTemp(104);
    hvac.setTempStep(1.0);
    hvac.setModes(HAHVAC::OffMode | HAHVAC::CoolMode | HAHVAC::HeatMode);
    hvac.onTargetTemperatureCommand(onTargetTemperatureCommand);
    hvac.onPowerCommand(onPowerCommand);
    hvac.onModeCommand(onModeCommand);

    mqtt.begin(mqtt_server, mqtt_user, mqtt_pwd);

}

/**************************************************************************/
/* Main loop                                                              */
/**************************************************************************/

void loop() {

    Balboa.loop();
    mqtt.loop();
    server.handleClient();
  
  if (WiFi.status() != WL_CONNECTED){ setup_wifi(); }             // Check WiFi connnection reconnect otherwise 
 
    if(millis() - ReportTimerPrevMillis  > ReportTimerMillis) {
    
          ReportTimerPrevMillis = millis();
          
          display.setValue(Balboa.LCD_display.c_str());
          if (Balboa.currentMode == MODE_EC) {
            mode.setValue("Econ");
          }
          else if (Balboa.currentMode == MODE_SL) {
            mode.setValue("Sleep");
          }
          else if (Balboa.currentMode == MODE_ST) {
            mode.setValue("Standard");
          }
          waterTemp.setValue(Balboa.waterTemperature);
          manual.setState(Balboa.manualOverride);
          hvac.setTargetTemperature(Balboa.desiredTemperature);
          hvac.setCurrentTemperature(Balboa.waterTemperature);
    } 
     
}

/**************************************************************************/
/* Subscribe to MQTT topic                                                */
/**************************************************************************/

void onButtonPress(HAButton* sender) {
  
    // Handling incoming messages

    Serial.println(sender->getName());

    String s_payload = sender->getName();
    sendCommand(s_payload);
}

void sendCommand(String s_payload) {
  
    if (s_payload == "Debug") {
        Balboa.debugBalboa = true;
    }
    else if (s_payload == "Auto") {
        if (Balboa.manualOverride)
            Balboa.manualOverride = false;
        else
            Balboa.manualOverride = true;
        manual.setState(Balboa.manualOverride);
    }
    else if (s_payload == "Stop") {
        Balboa.stop();
    }
    else if (s_payload == "Reset") {
        ESP.restart();
    }      
}
