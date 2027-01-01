#include <Arduino.h>
#include "SeaRobLogger.h"
#include "SeaRobPotentiometer.h"
#include "SeaRobSpringButton.h"
#include "SeaRob_INA219.h"
#include "SeaRob_SSD1306.h"
#include "SeaRob_DRV8871.h"

// NOTE: Tested only against the Arduino Nano R4 Board

// Constants: PIN map
#define PIN_I2C_SDA                 A4  // Dedicated SDA Output Pin (nano only)
#define PIN_I2C_SCL                 A5  // Dedicated SCL Output Pin (nano only)

#define PIN_PF_1_INPUT_LEVEL        A1  // Analog input from potentiometer
#define PIN_PF_1_INPUT_ENABLE       12  // Digital input from spring-button
#define PIN_PF_1_INPUT_REVERSE      11  // Digital input from spring-button
#define PIN_PF_1_IN1                3   // Digital PWM Pin, output to DRV8871 motor driver
#define PIN_PF_1_IN2                5   // Digital PWM Pin, output to DRV8871 motor driver

/*#define PIN_PF_2_INPUT              A2  // Analog input from potentiometer
#define PIN_PF_2_IN1                6   // Digital PWM Pin, output to DRV8871 motor driver
#define PIN_PF_2_IN2                9   // Digital PWM Pin, output to DRV8871 motor driver */


// Constants: OLED Display subsystem
#define OLED_I2C_ADDRESS            0x3C
#define OLED_DRAW_INTERVAL          40 // 25 frames per second maximum; slower if system clock runs slower


// Constants: Sensor subsystem
#define SENSOR1_I2C_ADDRESS         0x40
#define SENSOR2_I2C_ADDRESS         0x41
#define METER_READ_INTERVAL         3000


// Globals: Global Run state of the entire aplication.
unsigned long   startTime = 0; 
unsigned long   lastUpdateTime = 0;
String          buildName = String("cool-pf-control");
const char      buildTimestamp[] =  __DATE__ " " __TIME__;
const char      buildDatestamp[] = __DATE__;


// Globals: OLED Display subsystem, connected via I2C interface
boolean           useDisplay = true; 
SeaRob_SSD1306 *  seaDisplay = NULL;
unsigned long     lastDrawTime = 0;


// Globals: PowerFunctions Circuit 1
boolean                   usePowerSlot1 = true;
float                     currentPowerLevel1 = 0.0; // 0.0-1.0
boolean                   enableState1 = false;
boolean                   reverseState1 = false;
SeaRobPotentiometer  *    levelKnob1 = NULL;
SeaRobSpringButton *      enableButton1 = NULL;
SeaRobSpringButton *      reverseButton1 = NULL;
SeaRob_DRV8871 *          outputMotor1 = NULL;
SeaRob_INA219 *           sensor1 = NULL;
SeaRob_INA219_Sample      sensorSample1;


// Globals: PowerFunctions Circuit 2
boolean                   usePowerSlot2 = false;
/*float                     currentPowerLevel2 = 1.0; // 0.0-1.0
SeaRobPotentiometer  *    inputKnob2 = NULL;
SeaRob_DRV8871 *          outputMotor2 = NULL;
SeaRob_INA219 *           sensor2 = NULL;
SeaRob_INA219_Sample      sensorSample2; */


/*
 * Called every draw-refresh-time
 */
static void onDrawDisplay(SeaRob_SSD1306 &oled, long updateTime) {
  // bclogger("onDraw: %s %ld", oled->GetName().c_str(), updateTime);
  Adafruit_SSD1306 &display = oled.getDisplayRef();

  seaDisplay->clear();
       
  // Title with Fun little animation to prove that we are not locked up.
  seaDisplay->drawTitle("coolpower", 38, 1);
  seaDisplay->drawCircleAnimation(updateTime, 123, 103, 0, true);
  seaDisplay->drawCircleAnimation(updateTime, 24, 4, 0, false);
  display.drawLine(0, 11, 128, 11, SSD1306_WHITE); 

  // middle vertical line
  display.drawLine(63, 12, 63, 64, SSD1306_WHITE); 

  // Power Functions Port 1
  // TODO: if sample is too old, dont display it.
  #define LINE_BUFFER_SIZE 20
  int colOffset = 0;
  if (usePowerSlot1) {
    display.setTextSize(2);
    display.setCursor(colOffset, 18);
    char l1Buffer[10];
    snprintf(l1Buffer, LINE_BUFFER_SIZE, "%4d", (int) sensorSample1.current_mA);
    display.println(l1Buffer);
    display.setTextSize(1);
    display.setCursor(colOffset + 48, 25);
    display.println(F("mA"));
    
    display.setTextSize(2);
    display.setCursor(colOffset, 37);
    char l2Buffer[LINE_BUFFER_SIZE];
    snprintf(l2Buffer, LINE_BUFFER_SIZE, "%4d", (int) (sensorSample1.busvoltage * 1000.0f));
    display.println(l2Buffer);
    display.setTextSize(1);
    display.setCursor(colOffset + 48, 45);
    display.println(F("mV"));

    display.setTextSize(1);
    display.setCursor(colOffset + 6, 56);
    char lYoBuffer[LINE_BUFFER_SIZE];
    snprintf(lYoBuffer, LINE_BUFFER_SIZE, "%c %s %d", 
      enableState1 ? '*' : '-', reverseState1 ? "->" : "<-", (int) (currentPowerLevel1 * 100.0));
    display.println(lYoBuffer);
  }
      
  // Push the buffer to the physical OLED
  display.display();


  /*
      colOffset = 68;
      
      // Power Functions Port 2
      if (usePowerSlot2) {
        display.setTextSize(2);
        display.setCursor(colOffset, 18);
        char l3Buffer[10];
        snprintf(l3Buffer, LINE_BUFFER_SIZE, "%4d", (int) sensorSample2.current_mA);
        display.println(l3Buffer);
        display.setTextSize(1);
        display.setCursor(colOffset + 48, 25);
        display.println(F("mA"));

        display.setTextSize(2);
        display.setCursor(colOffset, 37);
        char l4Buffer[10];
        snprintf(l4Buffer, LINE_BUFFER_SIZE, "%4d", (int) (sensorSample2.busvoltage * 1000.0f));
        display.println(l4Buffer);
        display.setTextSize(1);
        display.setCursor(colOffset + 48, 45);
        display.println(F("mV")); 
      }

      if (usePowerSlot2) {
        display.setTextSize(1);
        display.setCursor(colOffset + 6, 56);
        char lYoBuffer[20];
        snprintf(lYoBuffer, LINE_BUFFER_SIZE, "pf-2: %d", (int) (currentPowerLevel2 * 100.0));
        display.println(lYoBuffer);
      } */
}



/*
 * Callback from potentiometer, when dial hits a new value.
 */
static void onChangePowerLevel1(SeaRobPotentiometer *pot, long updateTime, float newValue) {
  currentPowerLevel1 = newValue;
  bclogger("%s: toggled to %0.2f", pot->GetName().c_str(), currentPowerLevel1);
  updateMotorOutput();
}

static void onButtonDownEnable1(SeaRobSpringButton *button, long updateTime) {
  enableState1 = !enableState1;
  bclogger("%s: toggled to %d", button->GetName().c_str(), enableState1);
  updateMotorOutput();
}

static void onButtonDownReverse1(SeaRobSpringButton *button, long updateTime) {
  reverseState1 = !reverseState1;
  bclogger("%s: toggled to %d", button->GetName().c_str(), reverseState1);
  updateMotorOutput();
}

static void updateMotorOutput() {
  if (!outputMotor1)
    return;

   if (!enableState1) {
      outputMotor1->setPower(0.0f);
      outputMotor1->setDirection(MotorDirection_Off);
   } else {
      outputMotor1->setPower(currentPowerLevel1);
      //outputMotor1->setDirection(reverseState1 ? MotorDirection_Reverse : MotorDirection_Forward);
      outputMotor1->setDirection(MotorDirection_Forward);
  }
}



/*
 * Callback from the current sensor, called at the pre-arranged sample rate.
 */
static void onSampleRead(const SeaRob_INA219& sensor, long updateTime, const SeaRob_INA219_Sample& sample) {

  // Copy the sample to local buffer.
  sensorSample1 = sample;

  /*Serial.print(F("Bus Voltage:   ")); Serial.print(sensorSample1.busvoltage); Serial.println(F(" V"));
  Serial.print(F("Shunt Voltage: ")); Serial.print(sensorSample1.shuntvoltage); Serial.println(F(" mV"));
  Serial.print(F("Load Voltage:  ")); Serial.print(sensorSample1.loadvoltage); Serial.println(F(" V"));
  Serial.print(F("Current:       ")); Serial.print(sensorSample1.current_mA); Serial.println(F(" mA"));
  Serial.print(F("Power:         ")); Serial.print(sensorSample1.power_mW); Serial.println(F(" mW")); */
}



/*
 * Entrypoint: called once when the program first starts, just to initialize all the sub-components.
 */
void setup() {  
  
  // Record what time we started.
  startTime = millis();

  delay(5000);
  
  // Init the serial line; important for debug messages back to the Arduino Serial Monitor.
  Serial.begin(19200);
  bclogger(""); // Skip line to seperate from last instance of the program.
  bclogger("setup: \"%s\"", buildName.c_str());
  bclogger("build: \"%s\"", buildTimestamp);

  if (true) {
    Wire.begin();
    Wire.setTimeout(3000);
    Wire.setClock(100000);
  }
  
  // Init the OLED display
  if (useDisplay) {
    bclogger("setup: OLED start...");
    seaDisplay = new SeaRob_SSD1306(buildTimestamp, OLED_I2C_ADDRESS, &onDrawDisplay);
    seaDisplay->Init(startTime);
    bclogger("setup: OLED complete");
  }

  // PowerFunctions circuit 1
  if (usePowerSlot1) {
    bclogger("setup: powerFunctions1 start...");

    levelKnob1 = new SeaRobPotentiometer("pf-1-dial", PIN_PF_1_INPUT_LEVEL, &onChangePowerLevel1);
    levelKnob1->Init(startTime);
    enableButton1 = new SeaRobSpringButton("pf-1-enable", PIN_PF_1_INPUT_ENABLE, true, &onButtonDownEnable1);
    enableButton1->Init(startTime);
    reverseButton1 = new SeaRobSpringButton("pf-1-reverse", PIN_PF_1_INPUT_REVERSE, true, &onButtonDownReverse1);
    reverseButton1->Init(startTime);
    outputMotor1 = new SeaRob_DRV8871("pf-1-output", PIN_PF_1_IN1, PIN_PF_1_IN2);
    outputMotor1->Init(startTime);
    sensor1 = new SeaRob_INA219("pf-1-sensor", SENSOR1_I2C_ADDRESS, METER_READ_INTERVAL, &onSampleRead);
    sensor1->Init(startTime);
     
    bclogger("setup: powerFunctions1 complete");
  }

  if (usePowerSlot2) {
    // TODO
  }

  // Init the rest of our internal state.
  bclogger("setup: complete for \"%s\"", buildName.c_str()); 
}


/**
 * Main Loop: called over and over again as the robot runs.
 * Disopatches this event to all the subsystems.
 */
void loop() {

  // Get the current time.
  lastUpdateTime = millis();

  if (usePowerSlot1) {
    if (levelKnob1) 
      levelKnob1->ProcessLoop(lastUpdateTime);
    if (enableButton1)
      enableButton1->ProcessLoop(lastUpdateTime);
    if (reverseButton1)
      reverseButton1->ProcessLoop(lastUpdateTime);
    if (outputMotor1)
      outputMotor1->ProcessLoop(lastUpdateTime);
    if (sensor1)
      sensor1->ProcessLoop(lastUpdateTime);
  } 

  if (usePowerSlot2) {
     // TODO
  }

  if (useDisplay) {
    if (seaDisplay) 
      seaDisplay->ProcessLoop(lastUpdateTime);
  }  
}
