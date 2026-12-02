/* ZNERV final ESP32 controller + BLE bridge (isolated DAC bench use).
   IMPORTANT: DISCONNECT all stimulation, electrode, MOSFET/op-amp and body-load circuitry.
   DAC VOUT may connect ONLY to a high-impedance voltmeter/oscilloscope.
   Bench DAC writes are OFF by default. Set ENABLE_BENCH_DAC to 1 ONLY after isolation.
   No current is measured or delivered by this test code. No patient use.
   Not an independently safe or validated emergency stop.
*/
#include <Arduino.h>
#include <Wire.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <math.h>

// DAC interface matches esp32nov26.ino; verify address against A0 wiring.
#define ENABLE_BENCH_DAC 0   // 0 = all-digital simulation; 1 = isolated DAC VOUT bench test
constexpr uint8_t SDA_PIN = 21, SCL_PIN = 22, DAC_ADDRESS = 0x4C;
constexpr uint8_t BENCH_ARM_PIN = 27; // physical jumper GPIO27 -> GND, ONLY for isolated DAC/meter bench test
// Assumptions from esp32nov26.ino: 2.5-V full-scale and 100 mV per "mA equivalent".
// VERIFY reference mode, supply, and scaling on your specific AD5693R module.
constexpr float DAC_FULL_SCALE_V = 2.5f, BENCH_VOLTS_PER_MODE = 0.10f;
constexpr float MAX_BENCH_V = 0.40f;
static const char* SERVICE_UUID = "a2e50600-7b6f-4d7e-9e00-b34ec3f2c130";
static const char* COMMAND_UUID = "a2e50601-7b6f-4d7e-9e00-b34ec3f2c130";
static const char* STATUS_UUID  = "a2e50602-7b6f-4d7e-9e00-b34ec3f2c130";

constexpr uint32_t RAMP_MS = 30000UL;
constexpr uint32_t HOLD_MS = 1200000UL;
constexpr uint32_t TOTAL_MS = RAMP_MS * 2 + HOLD_MS;
constexpr uint32_t HEARTBEAT_TIMEOUT_MS = 5000UL;
constexpr uint32_t UPDATE_INTERVAL = 20UL, PRINT_INTERVAL = 1000UL;
constexpr float MODES_MA[6] = {1.5f,2.0f,2.5f,3.0f,3.5f,4.0f};

enum SessionState { IDLE, RAMP_UP, HOLD, RAMP_DOWN, EMERGENCY_STOP, FAULT };
SessionState sessionState = IDLE;
BLECharacteristic* statusCharacteristic = nullptr;
BLEAdvertising* advertising = nullptr;
volatile bool bleConnected = false;
volatile bool bleDisconnected = false;

// Cross-task commands are transferred via an RTOS queue, not executed in BLE callbacks.
struct Command { char text[24]; };
QueueHandle_t commandQueue;
uint8_t modeIndex = 2;
uint32_t sessionStarted = 0, stopStarted = 0, lastHeartbeat = 0, lastUpdate = 0, lastPrint = 0;
float simulatedCurrentMa = 0.0f, stopFromMa = 0.0f;
bool stopping = false, heartbeatSeen = false;
float dacCommandV = 0.0f;   // requested voltage, NOT measured voltage
bool dacFault = false;
bool bleSession = false; // Serial runs locally; BLE runs only with live heartbeat
bool benchArmed() {
#if ENABLE_BENCH_DAC
  return digitalRead(BENCH_ARM_PIN) == LOW;
#else
  return false;
#endif
}

bool sendBenchDac(float voltage) {
  voltage = constrain(voltage, 0.0f, MAX_BENCH_V);
#if ENABLE_BENCH_DAC
  if (voltage > 0.0f && !benchArmed()) { dacFault = true; return false; }
#endif
#if ENABLE_BENCH_DAC
  uint16_t code = (uint16_t)lroundf((voltage / DAC_FULL_SCALE_V) * 65535.0f);
  Wire.beginTransmission(DAC_ADDRESS);
  Wire.write(0x30);  // 16-bit write-and-update command used in esp32nov26.ino
  Wire.write((uint8_t)(code >> 8));
  Wire.write((uint8_t)(code & 0xFF));
  if (Wire.endTransmission() != 0) { dacFault = true; return false; }
#endif
  dacCommandV = voltage;
  return true;
}

void zeroBenchDac() {
  // Best effort only. A separate hardwired output-disconnect is needed for real safety.
  sendBenchDac(0.0f);
  dacCommandV = 0.0f;
}


bool active() { return sessionState==RAMP_UP || sessionState==HOLD || sessionState==RAMP_DOWN; }

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer*) override { bleConnected = true; bleDisconnected = false; }
  void onDisconnect(BLEServer*) override { bleConnected = false; bleDisconnected = true; }
};
class CommandCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* ch) override {
    auto value = ch->getValue();
    if (value.length() == 0 || value.length() >= 24 || !commandQueue) return;
    Command item = {};
    strncpy(item.text, value.c_str(), sizeof(item.text)-1);
    xQueueSend(commandQueue, &item, 0);
  }
};

void setFault(const char* reason) {
  zeroBenchDac(); simulatedCurrentMa = 0; stopping = false; sessionState = FAULT;
  Serial.print("BENCH CONTROLLER FAULT: "); Serial.println(reason);
}

void printMenu() {
  Serial.println("\n===== ZNERV BLE + AD5693R BENCH =====");
  for (int i=0;i<6;i++) Serial.printf("%d = %.1f mA-equivalent\n",i+1,MODES_MA[i]);
  Serial.println("Serial: R = Start; S = 30s graceful stop; E = immediate ESTOP; X = Reset; M = Menu");
  Serial.println("BLE: MODE:2.5 / START / STOP / ESTOP / RESET / HEARTBEAT");
  Serial.println("No output-current measurement. No stimulation assembly permitted.");
}

void emergencyStop() {
  zeroBenchDac();
  simulatedCurrentMa = 0;
  stopping = false;
  sessionState = dacFault ? FAULT : EMERGENCY_STOP;
  Serial.println("ESTOP: immediate DAC zero requested; verify VOUT with meter");
}

void gracefulStop() {
  if (!active()) { Serial.println("STOP ignored: no active session"); return; }
  if (stopping) { Serial.println("STOP already ramping to zero"); return; }
  // Preserve the current target at the moment STOP was received.
  stopFromMa = simulatedCurrentMa;
  stopStarted = millis();
  stopping = true;
  sessionState = RAMP_DOWN;
  Serial.printf("STOP accepted: ramp down from %.3f mA-equivalent over 30 seconds\n", stopFromMa);
}

void handleCommand(const char* raw, bool fromBle) {
  String cmd(raw); cmd.trim(); cmd.toUpperCase();
  uint32_t now = millis();
  if (cmd=="HEARTBEAT") {
    if (fromBle) { heartbeatSeen=true; lastHeartbeat=now; }
    return;
  }
  if (cmd=="M") { printMenu(); return; }
  if (cmd=="S" || cmd=="STOP") { gracefulStop(); return; }
  if (cmd=="E" || cmd=="ESTOP") { emergencyStop(); return; }
  if (cmd=="X" || cmd=="RESET") {
    if (sessionState==FAULT || sessionState==EMERGENCY_STOP) {
      if (!sendBenchDac(0.0f)) { setFault("ZERO_COMMAND_FAILED"); return; }
      sessionState=IDLE; simulatedCurrentMa=0; stopping=false;
      heartbeatSeen=false; bleSession=false; dacFault=false;
      Serial.println("RESET: controller idle");
    }
    return;
  }
  if (cmd.startsWith("MODE:") || (cmd.length()==1 && cmd[0]>='1' && cmd[0]<='6')) {
    if (sessionState!=IDLE) { Serial.println("Stop before changing mode"); return; }
    if (cmd.length()==1) modeIndex=cmd[0]-'1';
    else {
      float requested=cmd.substring(5).toFloat();
      bool found=false;
      for(uint8_t i=0;i<6;i++) if(fabsf(requested-MODES_MA[i])<0.01f) {
        modeIndex=i; found=true; break;
      }
      if(!found) { Serial.println("Invalid current mode"); return; }
    }
    Serial.printf("Selected nominal mode: %.1f mA-equivalent\n",MODES_MA[modeIndex]);
    return;
  }
  if(cmd=="R" || cmd=="START") {
    if(dacFault || sessionState!=IDLE) { Serial.println("Cannot start: not IDLE"); return; }
    if(fromBle && (!bleConnected || !heartbeatSeen || now-lastHeartbeat>=HEARTBEAT_TIMEOUT_MS)) {
      Serial.println("Cannot start: BLE heartbeat required"); return;
    }
#if ENABLE_BENCH_DAC
    if(!benchArmed()) { Serial.println("Cannot start: isolated DAC bench jumper not armed"); return; }
#endif
    if(!sendBenchDac(0.0f)) { setFault("DAC_ZERO_FAILED"); return; }
    sessionStarted=now; lastUpdate=now; lastPrint=now;
    stopping=false; simulatedCurrentMa=0; sessionState=RAMP_UP; bleSession=fromBle;
    Serial.printf("SESSION STARTED: %.1f mA-equivalent, 30s up / 20min hold / 30s down\n",MODES_MA[modeIndex]);
    return;
  }
  Serial.print("Unknown command: "); Serial.println(cmd);
}

void updateSession() {
  uint32_t now=millis();
  if (!active()) return;
  if (bleSession && (!bleConnected || !heartbeatSeen || now-lastHeartbeat>=HEARTBEAT_TIMEOUT_MS)) {
    setFault("BLE_OR_HEARTBEAT_LOST"); return;
  }
#if ENABLE_BENCH_DAC
  if (!benchArmed()) { setFault("BENCH_JUMPER_REMOVED"); return; }
#endif
  if ((uint32_t)(now-lastUpdate) < UPDATE_INTERVAL) return;
  lastUpdate=now;
  float target=MODES_MA[modeIndex];
  uint32_t elapsed=now-sessionStarted;
  if (stopping) {
    uint32_t stopElapsed = now - stopStarted;
    if (stopElapsed >= RAMP_MS) {
      simulatedCurrentMa = 0;
      if (!sendBenchDac(0)) { setFault("DAC_ZERO_FAILED"); return; }
      sessionState = IDLE;
      stopping = false;
      bleSession = false;
      Serial.println("STOP complete: 30-second graceful ramp finished; DAC zero requested");
      return;
    }
    sessionState = RAMP_DOWN;
    simulatedCurrentMa = stopFromMa * (1.0f - float(stopElapsed) / float(RAMP_MS));
  } else if (elapsed<RAMP_MS) {
    sessionState=RAMP_UP;
    simulatedCurrentMa=target*(float)elapsed/RAMP_MS;
  } else if (elapsed<RAMP_MS+HOLD_MS) {
    sessionState=HOLD;
    simulatedCurrentMa=target;
  } else if (elapsed<TOTAL_MS) {
    sessionState=RAMP_DOWN;
    simulatedCurrentMa=target*(1.0f-(float)(elapsed-RAMP_MS-HOLD_MS)/RAMP_MS);
  } else {
    simulatedCurrentMa=0; sessionState=IDLE; bleSession=false;
    Serial.println("SESSION COMPLETE: 21 minutes, DAC zero requested");
  }
  if(!sendBenchDac(simulatedCurrentMa * BENCH_VOLTS_PER_MODE)) setFault("DAC_I2C_FAULT");
  if ((uint32_t)(now-lastPrint)>=PRINT_INTERVAL) {
    lastPrint=now;
    Serial.printf("State=%d  elapsed=%lus  nominal commanded=%.3fmA  DAC command=%.4fV\n",
       (int)sessionState,(unsigned long)(elapsed/1000UL),simulatedCurrentMa,dacCommandV);
  }
}

// Compact ASCII status always <= 20 bytes, so it works with the minimum BLE MTU.
// FORMAT: stateCode,modeIndex,secondsRemaining,simulatedCurrentMa,commandedDacMv
// Example: H,2,1198,2.50   state I=idle U=up H=hold D=scheduled down G=STOP down E=estop F=fault
void publishStatus() {
  char code='I';
  switch(sessionState) {
    case IDLE: code='I'; break; case RAMP_UP: code='U'; break;
    case HOLD: code='H'; break; case RAMP_DOWN: code='D'; break;
    case EMERGENCY_STOP: code='E'; break; case FAULT: code='F'; break;
  }
  uint32_t remaining=0, now=millis();
  if(active()) {
    if (stopping) {
      uint32_t elapsed = now-stopStarted;
      remaining = elapsed<RAMP_MS ? (RAMP_MS-elapsed+999)/1000 : 0;
    } else {
      uint32_t elapsed=now-sessionStarted;
      remaining=elapsed<TOTAL_MS ? (TOTAL_MS-elapsed+999)/1000 : 0;
    }
  }
  // G = graceful early-stop ramp; D = programmed end-of-session ramp.
  if (stopping && active()) code='G';
  char status[36];
  snprintf(status,sizeof(status),"%c,%u,%lu,%.2f,%.0f",code,(unsigned)modeIndex,(unsigned long)remaining,simulatedCurrentMa,dacCommandV*1000.0f);
  statusCharacteristic->setValue((uint8_t*)status,strlen(status));
  if(bleConnected) statusCharacteristic->notify();
}

void setup() {
  Serial.begin(115200);
#if ENABLE_BENCH_DAC
  pinMode(BENCH_ARM_PIN, INPUT_PULLUP);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
#endif
  zeroBenchDac();
  commandQueue=xQueueCreate(12,sizeof(Command));
  if(!commandQueue) { Serial.println("Cannot create command queue"); while(true) delay(1000); }
  BLEDevice::init("ZNERV-BENCH");
  BLEServer* server=BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());
  BLEService* service=server->createService(SERVICE_UUID);
  BLECharacteristic* commands=service->createCharacteristic(COMMAND_UUID, BLECharacteristic::PROPERTY_WRITE);
  commands->setCallbacks(new CommandCallbacks());
  statusCharacteristic=service->createCharacteristic(STATUS_UUID, BLECharacteristic::PROPERTY_READ|BLECharacteristic::PROPERTY_NOTIFY);
  statusCharacteristic->addDescriptor(new BLE2902());
  service->start();
  advertising=BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->start();
  publishStatus();
  Serial.println("ZNERV-BENCH BLE ready. STIMULATION CIRCUIT MUST BE DISCONNECTED.");
  printMenu();
#if ENABLE_BENCH_DAC
  Serial.println("ISOLATED DAC BENCH WRITES ENABLED: VOUT ONLY TO HIGH-IMPEDANCE METER");
#else
  Serial.println("DAC WRITES DISABLED - SIMULATION ONLY");
#endif
}

void loop() {
  if(bleDisconnected) {
    bleDisconnected=false;
    if(active() && bleSession) setFault("BLE_DISCONNECTED");
    heartbeatSeen=false;
    advertising->start();
  }
  // Match original firmware serial controls, while BLE uses the same command handler.
  for (int n=0; n<16 && Serial.available(); ++n) {
    char key=(char)Serial.read();
    if (key!='\r' && key!='\n') {
      char one[2]={key,'\0'};
      handleCommand(one,false);
    }
  }
  Command c;
  for(int n=0;n<8 && xQueueReceive(commandQueue,&c,0)==pdTRUE;n++) handleCommand(c.text,true);
  updateSession();
  static uint32_t lastPublish=0;
  if((uint32_t)(millis()-lastPublish)>=500) { publishStatus(); lastPublish=millis(); }
  delay(10);
}
