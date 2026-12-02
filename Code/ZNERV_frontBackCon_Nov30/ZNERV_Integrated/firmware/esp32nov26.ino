
#include <Arduino.h>
#include <Wire.h>
#include <math.h>

// ===== AD5693R CONNECTIONS =====
#define SDA_PIN 21
#define SCL_PIN 22
#define DAC_ADDRESS 0x4C

// ===== TIMING =====
const unsigned long RAMP_TIME = 30000UL;
const unsigned long HOLD_TIME = 1200000UL;
const unsigned long UPDATE_INTERVAL = 20UL;

// ===== CURRENT MODES (mA) =====
const float currentModes[6] = {
  1.5, 2.0, 2.5, 3.0, 3.5, 4.0
};

// ===== DAC CALIBRATION =====
// Assumed DAC full scale: 2.5 V.
// EXAMPLE ONLY: 0.25 V corresponds to 2.5 mA.
// Replace with your measured circuit calibration.
const float DAC_FULL_SCALE_V = 2.5;
const float CONTROL_VOLTS_PER_MA = 0.10;

// ===== STATE MACHINE =====
enum State {
  IDLE,
  SAFETY_CHECK,
  RAMP_UP,
  RUNNING,
  RAMP_DOWN,
  EMERGENCY_STOP,
  FAULT
};

State state = IDLE;

int selectedMode = 2;  // Default: 2.5 mA

unsigned long stateStart = 0;
unsigned long lastUpdate = 0;

float targetCurrent = 2.5;
bool outputEnabled = false;

// ===== WRITE TO 16-BIT DAC =====
bool writeDAC(uint16_t value) {
  Wire.beginTransmission(DAC_ADDRESS);

  Wire.write(0x30);
  Wire.write((uint8_t)(value >> 8));
  Wire.write((uint8_t)(value & 0xFF));

  return Wire.endTransmission() == 0;
}

// ===== DAC OUTPUT VOLTAGE =====
bool setDACVoltage(float voltage) {
  voltage = constrain(
    voltage, 0.0f, DAC_FULL_SCALE_V
  );

  uint16_t dacValue = (uint16_t)roundf(
    (voltage / DAC_FULL_SCALE_V) * 65535.0f
  );

  return writeDAC(dacValue);
}

// ===== SET REQUESTED CURRENT =====
// This controls DAC voltage, not measured current.
bool setCurrent(float currentMA) {
  float voltage = currentMA * CONTROL_VOLTS_PER_MA;
  return setDACVoltage(voltage);
}

// ===== FAULT HANDLING =====
void enterFault() {
  outputEnabled = false;
  state = FAULT;
  writeDAC(0);
  Serial.println("FAULT - Check hardware and DAC");
}

// ===== SAFE OUTPUT UPDATE =====
void updateCurrent(float currentMA) {
  if (!setCurrent(currentMA)) {
    enterFault();
  }
}

// ===== EMERGENCY STOP =====
void emergencyStop() {
  outputEnabled = false;
  state = EMERGENCY_STOP;
  writeDAC(0);

  Serial.println("EMERGENCY STOP ACTIVATED");
}

// ===== START NEW SESSION =====
void startSession() {
  if (state != IDLE) {
    Serial.println("System not idle");
    return;
  }

  targetCurrent = currentModes[selectedMode];

  state = SAFETY_CHECK;

  // Verify DAC communication and zero command.
  if (!setCurrent(0.0)) {
    enterFault();
    return;
  }

  // Additional physical safety checks
  // must be implemented before human use.

  outputEnabled = true;
  stateStart = millis();
  lastUpdate = millis();

  state = RAMP_UP;

  Serial.print("Starting mode: ");
  Serial.print(targetCurrent);
  Serial.println(" mA");
}

// ===== STATE MACHINE =====
void updateStateMachine() {
  unsigned long now = millis();
  unsigned long elapsed = now - stateStart;

  switch (state) {

    case IDLE:
      break;

    case SAFETY_CHECK:
      break;

    case RAMP_UP: {
      if (elapsed >= RAMP_TIME) {
        updateCurrent(targetCurrent);

        if (state == FAULT) break;

        state = RUNNING;
        stateStart = now;

        Serial.println("Ramp complete");
        Serial.println("20-minute hold started");
      }
      else if (now - lastUpdate >= UPDATE_INTERVAL) {
        lastUpdate = now;

        float fraction =
          (float)elapsed / RAMP_TIME;

        updateCurrent(targetCurrent * fraction);
      }
      break;
    }

    case RUNNING:
      if (elapsed >= HOLD_TIME) {
        state = RAMP_DOWN;
        stateStart = now;
        lastUpdate = now;

        Serial.println("Hold complete");
        Serial.println("Ramp down started");
      }
      break;

    case RAMP_DOWN: {
      if (elapsed >= RAMP_TIME) {
        updateCurrent(0.0);

        if (state == FAULT) break;

        outputEnabled = false;
        state = IDLE;

        Serial.println("Session complete");
        Serial.println("Output set to zero");
      }
      else if (now - lastUpdate >= UPDATE_INTERVAL) {
        lastUpdate = now;

        float fraction =
          1.0f - ((float)elapsed / RAMP_TIME);

        updateCurrent(targetCurrent * fraction);
      }
      break;
    }

    case EMERGENCY_STOP:
      break;

    case FAULT:
      break;
  }
}

// ===== SERIAL MENU =====
void printMenu() {
  Serial.println();
  Serial.println("===== ZNERV CONTROL =====");

  for (int i = 0; i < 6; i++) {
    Serial.print(i + 1);
    Serial.print(" = ");
    Serial.print(currentModes[i], 1);
    Serial.println(" mA");
  }

  Serial.println("R = Start selected mode");
  Serial.println("S = Emergency stop");
  Serial.println("X = Reset after stop/fault");
  Serial.println("=========================");
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  delay(500);

  if (!writeDAC(0)) {
    enterFault();
  }

  printMenu();
}

// ===== MAIN LOOP =====
void loop() {

  if (Serial.available()) {
    char command = Serial.read();

    if (command == 'S' || command == 's') {
      emergencyStop();
    }

    else if (command == 'X' || command == 'x') {
      if (state == EMERGENCY_STOP ||
          state == FAULT) {

        if (writeDAC(0)) {
          state = IDLE;
          Serial.println("System reset");
        }
        else {
          enterFault();
        }
      }
    }

    else if (command >= '1' && command <= '6') {
      if (state == IDLE) {
        selectedMode = command - '1';

        Serial.print("Selected: ");
        Serial.print(currentModes[selectedMode], 1);
        Serial.println(" mA");
      }
      else {
        Serial.println("Stop before changing mode");
      }
    }

    else if (command == 'R' || command == 'r') {
      startSession();
    }
  }

  if (outputEnabled) {
    updateStateMachine();
  }
}
