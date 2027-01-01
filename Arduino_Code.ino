
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <BH1750.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// =============================================
//          PROJECT SETTINGS
//          Change values here if needed
// =============================================

// Minimum light required during calibration
const float MIN_CALIBRATION_LUX = 2000.0;

// Power and light performance threshold
const float PERFORMANCE_THRESHOLD = 80.0;

// Calibration settings
const int CALIBRATION_SAMPLES = 5;

// Servo settings
const int SERVO_PIN = 9;
const int HOME_ANGLE = 0;
const int WIPE_ANGLE = 90;

// Servo movement timing
const int SERVO_STEP_DELAY = 27;
const int SERVO_PAUSE = 250;

// Cleaning and rechecking timing
const unsigned long RECHECK_DELAY = 7000;

// Normal monitoring interval
const unsigned long READING_INTERVAL = 3000;

// =============================================
//               HARDWARE OBJECTS
// =============================================

LiquidCrystal_I2C lcd(0x27, 16, 2);

Adafruit_INA219 ina219;
BH1750 lightMeter;
Servo wiperServo;

// =============================================
//              CALIBRATION DATA
// =============================================

float cleanPanelReference_W = 0.0;
float referenceLight_Lux = 0.0;

// Prevent unlimited automatic cleaning
bool manualInspectionRequired = false;

// =============================================
//                STATUS TYPES
// =============================================

enum SystemStatus {
  LIGHT_ERROR,
  SENSOR_ERROR,
  PANEL_NORMAL,
  LOW_SUNLIGHT,
  CLEANING_REQUIRED,
  MANUAL_INSPECT
};

// Store status messages in program flash
const __FlashStringHelper* statusText(SystemStatus status) {

  switch (status) {

    case LIGHT_ERROR:
      return F("LIGHT ERROR");

    case SENSOR_ERROR:
      return F("SENSOR ERROR");

    case PANEL_NORMAL:
      return F("PANEL NORMAL");

    case LOW_SUNLIGHT:
      return F("LOW SUNLIGHT");

    case CLEANING_REQUIRED:
      return F("CLEANING REQ");

    case MANUAL_INSPECT:
      return F("MANUAL INSPECT");

    default:
      return F("UNKNOWN");
  }
}

// =============================================
//             SOLAR POWER READING
// =============================================

float readSolarPower() {

  float busVoltage = ina219.getBusVoltage_V();

  float shuntVoltage =
      ina219.getShuntVoltage_mV();

  float current_mA =
      ina219.getCurrent_mA();

  // Actual panel terminal voltage
  float panelVoltage = busVoltage +
                       (shuntVoltage / 1000.0);

  // Convert current into amperes
  float current_A = current_mA / 1000.0;

  // Calculate panel output power
  return panelVoltage * current_A;
}

// =============================================
//                SERVO WIPE
// =============================================

void performWipe() {

  // Slowly move from home to cleaning position
  for (int angle = HOME_ANGLE;
       angle <= WIPE_ANGLE;
       angle++) {

    wiperServo.write(angle);
    delay(SERVO_STEP_DELAY);
  }

  delay(SERVO_PAUSE);

  // Slowly return to home position
  for (int angle = WIPE_ANGLE;
       angle >= HOME_ANGLE;
       angle--) {

    wiperServo.write(angle);
    delay(SERVO_STEP_DELAY);
  }

  delay(SERVO_PAUSE);
}

// =============================================
//              STATUS DECISION
// =============================================

SystemStatus determineStatus(float power,
                             float lux,
                             float performance) {

  // Validate power reference and power reading
  if (cleanPanelReference_W <= 0.0 ||
      power < 0.0) {

    return SENSOR_ERROR;
  }

  // Check power FIRST
  if (performance >= PERFORMANCE_THRESHOLD) {

    // Successful recovery resets inspection lock
    manualInspectionRequired = false;

    return PANEL_NORMAL;
  }

  // Light is checked only when power is insufficient
  if (lux < 0.0) {

    return LIGHT_ERROR;
  }

  // Validate calibrated light reference
  if (referenceLight_Lux <= 0.0) {

    return SENSOR_ERROR;
  }

  // Calculate minimum acceptable light
  // using 80% of calibrated light reference
  float minimumLight =
      referenceLight_Lux *
      (PERFORMANCE_THRESHOLD / 100.0);

  if (lux < minimumLight) {

    return LOW_SUNLIGHT;
  }

  // Prevent unlimited cleaning after two failures
  if (manualInspectionRequired) {

    return MANUAL_INSPECT;
  }

  return CLEANING_REQUIRED;
}

// =============================================
//             LCD DISPLAY FUNCTION
// =============================================

void displayMeasurements(float power,
                         float lux) {

  // Screen 1: Power and light
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("Power:"));
  lcd.print(power * 1000.0, 3);
  lcd.print(F("mW"));

  lcd.setCursor(0, 1);
  lcd.print(F("Lux:"));
  lcd.print(lux, 0);

  delay(2000);
}

// =============================================
//                   SETUP
// =============================================

void setup() {

  Serial.begin(9600);
  Wire.begin();

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print(F("SOLAR MONITOR"));

  lcd.setCursor(0, 1);
  lcd.print(F("Starting..."));

  Serial.println(F("================================"));
  Serial.println(F("SOLAR PANEL MONITORING SYSTEM"));
  Serial.println(F("================================"));

  // Initialise INA219
  if (!ina219.begin()) {

    Serial.println(F("ERROR: INA219 not detected!"));

    lcd.clear();
    lcd.print(F("INA219 ERROR!"));

    while (1);
  }

  // Initialise BH1750
  if (!lightMeter.begin()) {

    Serial.println(F("ERROR: BH1750 not detected!"));

    lcd.clear();
    lcd.print(F("BH1750 ERROR!"));

    while (1);
  }

  // Initialise servo
  wiperServo.attach(SERVO_PIN);
  wiperServo.write(HOME_ANGLE);

  Serial.println(F("Sensors connected successfully!"));
  Serial.println(F("Servo initialized!"));

  // ===========================================
  //           AUTOMATIC CALIBRATION
  // ===========================================

  lcd.clear();
  lcd.print(F("CALIBRATING..."));

  Serial.println(F("\nCLEAN PANEL CALIBRATION STARTED"));
  Serial.println(F("Keep panel clean and uncovered."));
  Serial.println(F("Minimum calibration light: 2000 lux"));

  float totalPower = 0.0;
  float totalLux = 0.0;

  int samplesCollected = 0;

  while (samplesCollected < CALIBRATION_SAMPLES) {

    float lux = lightMeter.readLightLevel();

    // Reject invalid light readings
    if (lux < 0.0) {

      lcd.setCursor(0, 1);
      lcd.print(F("LIGHT ERROR     "));

      Serial.println(F("Invalid light reading. Retrying..."));

      delay(1000);
      continue;
    }

    // Wait until minimum 2000 lux is reached
    if (lux < MIN_CALIBRATION_LUX) {

      lcd.setCursor(0, 1);
      lcd.print(F("WAITING LIGHT   "));

      Serial.println(F("Waiting for minimum 2000 lux..."));

      delay(1000);
      continue;
    }

    // Collect power and light readings
    float power = readSolarPower();

    totalPower += power;
    totalLux += lux;

    samplesCollected++;

    lcd.setCursor(0, 1);
    lcd.print(F("Reading: "));
    lcd.print(samplesCollected);
    lcd.print(F("/5   "));

    Serial.print(F("Calibration reading "));
    Serial.print(samplesCollected);

    Serial.print(F(" | Power: "));
    Serial.print(power * 1000.0, 4);
    Serial.print(F(" mW"));

    Serial.print(F(" | Light: "));
    Serial.print(lux, 1);
    Serial.println(F(" lux"));

    delay(1000);
  }

  // Calculate average calibration references
  cleanPanelReference_W =
      totalPower / CALIBRATION_SAMPLES;

  referenceLight_Lux =
      totalLux / CALIBRATION_SAMPLES;

  Serial.println(F("\nCALIBRATION COMPLETED"));

  Serial.print(F("Clean Power Reference: "));
  Serial.print(cleanPanelReference_W * 1000.0, 4);
  Serial.println(F(" mW"));

  Serial.print(F("Light Reference: "));
  Serial.print(referenceLight_Lux, 1);
  Serial.println(F(" lux"));

  // Validate calibration references
  if (cleanPanelReference_W <= 0.0 ||
      referenceLight_Lux <= 0.0) {

    lcd.clear();
    lcd.print(F("CALIBRATION ERR"));

    Serial.println(F("ERROR: Invalid calibration reference!"));

    while (1);
  }

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("CALIBRATION DONE"));

  lcd.setCursor(0, 1);
  lcd.print(F("Ref:"));
  lcd.print(cleanPanelReference_W * 1000.0, 3);
  lcd.print(F("mW"));

  delay(2500);

  Serial.println(F("Starting continuous monitoring..."));
}

// =============================================
//               MAIN PROGRAM
// =============================================

void loop() {

  // Read current measurements
  float solarPower = readSolarPower();

  float lux = lightMeter.readLightLevel();

  // Calculate power performance
  float performance = 0.0;

  if (cleanPanelReference_W > 0.0) {

    performance =
        (solarPower / cleanPanelReference_W) * 100.0;
  }

  // Calculate light performance
  float lightPerformance = 0.0;

  if (referenceLight_Lux > 0.0 && lux >= 0.0) {

    lightPerformance =
        (lux / referenceLight_Lux) * 100.0;
  }

  // Initial status decision
  SystemStatus status =
      determineStatus(solarPower, lux, performance);

  // ===========================================
  //             FIRST CLEANING ATTEMPT
  // ===========================================

  if (status == CLEANING_REQUIRED) {

    Serial.println(F("\nFIRST CLEANING ATTEMPT"));

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print(F("CLEANING 1/2"));

    lcd.setCursor(0, 1);
    lcd.print(F("Wiper operating"));

    performWipe();

    // Wait 7 seconds before checking again
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print(F("CLEANING DONE"));

    lcd.setCursor(0, 1);
    lcd.print(F("Rechecking..."));

    delay(RECHECK_DELAY);

    // Take fresh measurements
    solarPower = readSolarPower();
    lux = lightMeter.readLightLevel();

    performance =
        (solarPower / cleanPanelReference_W) * 100.0;

    lightPerformance = 0.0;

    if (lux >= 0.0) {

      lightPerformance =
          (lux / referenceLight_Lux) * 100.0;
    }

    status =
        determineStatus(solarPower, lux, performance);

    // =========================================
    //             SECOND CLEANING ATTEMPT
    // =========================================

    if (status == CLEANING_REQUIRED) {

      Serial.println(F("First cleaning unsuccessful."));
      Serial.println(F("Starting second cleaning attempt."));

      lcd.clear();

      lcd.setCursor(0, 0);
      lcd.print(F("CLEANING 2/2"));

      lcd.setCursor(0, 1);
      lcd.print(F("Wiper operating"));

      performWipe();

      // Wait 7 seconds before final checking
      lcd.clear();

      lcd.setCursor(0, 0);
      lcd.print(F("CLEANING DONE"));

      lcd.setCursor(0, 1);
      lcd.print(F("Final checking"));

      delay(RECHECK_DELAY);

      // Take final measurements
      solarPower = readSolarPower();
      lux = lightMeter.readLightLevel();

      performance =
          (solarPower / cleanPanelReference_W) * 100.0;

      lightPerformance = 0.0;

      if (lux >= 0.0) {

        lightPerformance =
            (lux / referenceLight_Lux) * 100.0;
      }

      status =
          determineStatus(solarPower, lux, performance);

      // Both attempts unsuccessful
      if (status == CLEANING_REQUIRED) {

        manualInspectionRequired = true;

        status = MANUAL_INSPECT;

        Serial.println(F("Both cleaning attempts failed."));
        Serial.println(F("MANUAL INSPECTION REQUIRED!"));
      }
    }
  }

  // ===========================================
  //                SERIAL MONITOR
  // ===========================================

  Serial.println(F("\n--------------------------------"));

  Serial.print(F("Solar Power: "));
  Serial.print(solarPower * 1000.0, 4);
  Serial.println(F(" mW"));

  Serial.print(F("Light Intensity: "));
  Serial.print(lux, 1);
  Serial.println(F(" lux"));

  Serial.print(F("Reference Power: "));
  Serial.print(cleanPanelReference_W * 1000.0, 4);
  Serial.println(F(" mW"));

  Serial.print(F("Reference Light: "));
  Serial.print(referenceLight_Lux, 1);
  Serial.println(F(" lux"));

  Serial.print(F("Power Performance: "));
  Serial.print(performance, 2);
  Serial.println(F(" %"));

  Serial.print(F("Light Performance: "));
  Serial.print(lightPerformance, 2);
  Serial.println(F(" %"));

  Serial.print(F("SYSTEM STATUS: "));
  Serial.println(statusText(status));

  Serial.println(F("--------------------------------"));

  // ===========================================
  //                  LCD DISPLAY
  // ===========================================

  // Screen 1: Measurements
  displayMeasurements(solarPower, lux);

  // Screen 2: System status
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("SYSTEM STATUS:"));

  lcd.setCursor(0, 1);
  lcd.print(statusText(status));

  delay(1000);

  // Remaining normal monitoring interval
  delay(READING_INTERVAL - 3000);
}
