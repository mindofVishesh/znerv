/* ZNERV protocol prototype, based on esp32nov26.ino.
 * SIMULATION ONLY: no GPIO, Wire, DAC or electrical output operations.
 * Requires ArduinoJson 7.x. Disconnect stimulation assembly before testing.
 */
#include <Arduino.h>
#include <ArduinoJson.h>
#include <math.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

constexpr uint32_t RAMP_TIME = 30000UL, HOLD_TIME = 1200000UL;
constexpr uint32_t TOTAL_TIME = 2 * RAMP_TIME + HOLD_TIME;
constexpr uint32_t HEARTBEAT_TIMEOUT = 5000UL, STATUS_INTERVAL = 1000UL;
constexpr float MODES[] = {1.5, 2.0, 2.5, 3.0, 3.5, 4.0};
enum State { IDLE, RAMP_UP, RUNNING, RAMP_DOWN, EMERGENCY_STOP, FAULT };
State state = IDLE;
const char* names[] = {"IDLE", "RAMP_UP", "RUNNING", "RAMP_DOWN", "EMERGENCY_STOP", "FAULT"};
float target = 2.5f, simulated = 0, rampFrom = 0;
uint32_t started = 0, downStarted = 0, lastHeartbeat = 0, lastStatus = 0, finalElapsed = 0;
bool heartbeatSeen = false, interrupted = false;
String sessionId, fault;
char line[512]; size_t used = 0; bool overflow = false;
struct Entry { String id, command, response; float target; };
Entry cache[32]; unsigned cacheNext = 0;

bool active() { return state == RAMP_UP || state == RUNNING || state == RAMP_DOWN; }
// Separate BLE-only sketch: USB is debug output only.
constexpr char SERVICE[]="b7e10001-7c42-4f6a-a7b2-8c4e00000001";
constexpr char RX[]="b7e10002-7c42-4f6a-a7b2-8c4e00000001";
constexpr char TX[]="b7e10003-7c42-4f6a-a7b2-8c4e00000001";
BLECharacteristic* tx=nullptr;
QueueHandle_t incoming=nullptr;
std::atomic<bool> connected{false}, linkChanged{false}, queueError{false};
struct Chunk { uint8_t size; char bytes[20]; };
class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer*) override { connected=true; linkChanged=true; }
  void onDisconnect(BLEServer*) override { connected=false; linkChanged=true; }
};
class RxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {
    auto value=c->getValue();
    if(!connected || linkChanged || queueError) return;
    if(value.length()>20 || !value.length()) { queueError=true; return; }
    Chunk chunk{}; chunk.size=value.length(); memcpy(chunk.bytes,value.c_str(),chunk.size);
    if(xQueueSend(incoming,&chunk,0)!=pdTRUE) queueError=true;
  }
};
void sendLine(const String& msg) {
  if(!connected || linkChanged || queueError) return;
  String framed=msg+"\n";
  for(size_t i=0;i<framed.length() && connected && !linkChanged && !queueError;i+=20) {
    size_t n=framed.length()-i; if(n>20) n=20;
    tx->setValue((uint8_t*)framed.c_str()+i,n); tx->notify(); delay(8);
  }
}
void send(JsonDocument& d) { String msg; serializeJson(d,msg); sendLine(msg); }
void status(const String& id = "") {
  uint32_t now = millis();
  JsonDocument d; d["type"] = "STATUS"; d["protocolVersion"] = 1;
  if (id.length()) d["commandId"] = id;
  d["state"] = names[state]; d["simulation"] = true; d["physicalOutputEnabled"] = false;
  d["targetCurrentMa"] = target; d["commandedCurrentMa"] = nullptr;
  d["simulatedCurrentMa"] = simulated; d["measuredCurrentMa"] = nullptr;
  d["measuredVoltageMv"] = nullptr; d["monitoringAvailable"] = false;
  d["sessionId"] = sessionId.length() ? sessionId.c_str() : nullptr;
  d["fault"] = fault.length() ? fault.c_str() : nullptr;
  d["elapsedSeconds"] = (active() ? now-started : finalElapsed)/1000;
  uint32_t remaining = 0;
  if (active()) {
    uint32_t e = interrupted ? now-downStarted : now-started;
    uint32_t duration = interrupted ? RAMP_TIME : TOTAL_TIME;
    remaining = e < duration ? duration-e : 0;
  }
  d["remainingSeconds"] = (remaining+999)/1000;
  d["heartbeatFresh"] = heartbeatSeen && now-lastHeartbeat < HEARTBEAT_TIMEOUT;
  send(d); lastStatus = now;
}
void finish(State next, const char* outcome, const char* reason) {
  bool wasActive = active(); if (wasActive) finalElapsed = millis()-started;
  simulated = 0; state = next;
  if (wasActive) {
    JsonDocument d; d["type"]="SESSION_ENDED"; d["sessionId"]=sessionId;
    d["outcome"]=outcome; d["reason"]=reason; d["elapsedMs"]=finalElapsed;
    d["simulation"]=true; send(d);
  }
  status();
}
void tick() {
  if (!active()) return;
  uint32_t now = millis(), elapsed = now-started;
  if (!heartbeatSeen || now-lastHeartbeat >= HEARTBEAT_TIMEOUT) {
    fault="HEARTBEAT_TIMEOUT"; finish(FAULT,"INTERRUPTED","HEARTBEAT_TIMEOUT"); return;
  }
  State old = state;
  if (interrupted) {
    uint32_t e = now-downStarted;
    if (e >= RAMP_TIME) { finish(IDLE,"STOPPED","USER_STOP"); return; }
    simulated = rampFrom*(1.0f-float(e)/RAMP_TIME);
  } else if (elapsed < RAMP_TIME) {
    state=RAMP_UP; simulated=target*float(elapsed)/RAMP_TIME;
  } else if (elapsed < RAMP_TIME+HOLD_TIME) { state=RUNNING; simulated=target; }
  else if (elapsed < TOTAL_TIME) {
    state=RAMP_DOWN; simulated=target*(1.0f-float(elapsed-RAMP_TIME-HOLD_TIME)/RAMP_TIME);
  } else { finish(IDLE,"COMPLETED","PROGRAM_COMPLETE"); return; }
  if (state != old) status();
}
void reply(const String& id, const String& cmd, float requested, bool ok, const char* message, bool remember=true) {
  JsonDocument d; d["type"]=ok?"ACK":"NACK"; d["commandId"]=id;
  d["command"]=cmd; d["state"]=names[state]; d["simulation"]=true;
  if(ok) d["message"]=message; else d["error"]=message;
  String response; serializeJson(d,response); sendLine(response);
  if(remember && id.length()) { cache[cacheNext]={id,cmd,response,requested}; cacheNext=(cacheNext+1)%32; }
}
void process() {
  JsonDocument d;
  if (deserializeJson(d,line) || !d.is<JsonObject>()) { reply("","",0,false,"INVALID_JSON",false); return; }
  if (!d["commandId"].is<const char*>() || !d["command"].is<const char*>()) { reply("","",0,false,"INVALID_REQUEST",false); return; }
  String id=d["commandId"].as<String>(), cmd=d["command"].as<String>();
  if (!id.length() || id.length()>64 || cmd.length()>24) { reply("","",0,false,"INVALID_REQUEST",false); return; }
  float requested = d["targetCurrentMa"].is<float>() ? d["targetCurrentMa"].as<float>() : -1;
  bool mutation = cmd=="START" || cmd=="STOP" || cmd=="ESTOP" || cmd=="RESET";
  if (mutation) for (auto& e:cache) if(e.id==id) {
    if(e.command==cmd && e.target==requested) sendLine(e.response);
    else reply(id,cmd,requested,false,"COMMAND_ID_CONFLICT",false);
    return;
  }
  if(cmd=="PING" || cmd=="HEARTBEAT") {
    if(cmd=="HEARTBEAT") { lastHeartbeat=millis(); heartbeatSeen=true; }
    reply(id,cmd,requested,true,cmd=="PING"?"PONG":"HEARTBEAT_OK",false);
  } else if(cmd=="STATUS") status(id);
  else if(cmd=="GET_INFO") {
    JsonDocument info; info["type"]="INFO"; info["commandId"]=id; info["firmwareVersion"]="2.1.0-ble-sim";
    info["protocolVersion"]=1; info["simulation"]=true; info["physicalOutputEnabled"]=false;
    info["monitoringAvailable"]=false; info["totalDurationSeconds"]=TOTAL_TIME/1000;
    JsonArray modes=info["targetCurrentModesMa"].to<JsonArray>(); for(float m:MODES) modes.add(m); send(info);
  } else if(cmd=="START") {
    if(state!=IDLE) { reply(id,cmd,requested,false,"DEVICE_NOT_IDLE"); return; }
    if(!heartbeatSeen || millis()-lastHeartbeat>=HEARTBEAT_TIMEOUT) { reply(id,cmd,requested,false,"HEARTBEAT_REQUIRED"); return; }
    bool valid=false; for(float m:MODES) if(requested==m) valid=true;
    if(!valid) { reply(id,cmd,requested,false,"INVALID_TARGET"); return; }
    target=requested; sessionId=id; started=millis(); finalElapsed=0; interrupted=false; simulated=0; state=RAMP_UP;
    reply(id,cmd,requested,true,"SIMULATION_STARTED"); status();
  } else if(cmd=="STOP") {
    if(!active()) { reply(id,cmd,requested,false,"NO_ACTIVE_SESSION"); return; }
    if(state!=RAMP_DOWN) { rampFrom=simulated; downStarted=millis(); interrupted=true; state=RAMP_DOWN; }
    reply(id,cmd,requested,true,"STOP_ACCEPTED"); status();
  } else if(cmd=="ESTOP") {
    fault="USER_ESTOP"; finish(EMERGENCY_STOP,"INTERRUPTED","USER_ESTOP"); reply(id,cmd,requested,true,"SIMULATION_STOPPED");
  } else if(cmd=="RESET") {
    if(state!=FAULT && state!=EMERGENCY_STOP) { reply(id,cmd,requested,false,"RESET_NOT_ALLOWED"); return; }
    state=IDLE; fault=""; sessionId=""; finalElapsed=0; simulated=0; heartbeatSeen=false;
    reply(id,cmd,requested,true,"RESET_OK"); status();
  } else reply(id,cmd,requested,false,"UNKNOWN_COMMAND",false);
}
void setup() {
  Serial.begin(115200);
  incoming=xQueueCreate(64,sizeof(Chunk));
  if(!incoming) { Serial.println("BLE queue allocation failed"); return; }
  BLEDevice::init("ZNERV-SIM");
  BLEServer* server=BLEDevice::createServer(); server->setCallbacks(new ServerCallbacks());
  BLEService* service=server->createService(SERVICE);
  tx=service->createCharacteristic(TX,BLECharacteristic::PROPERTY_NOTIFY);
  tx->addDescriptor(new BLE2902());
  auto rx=service->createCharacteristic(RX,BLECharacteristic::PROPERTY_WRITE);
  rx->setCallbacks(new RxCallbacks()); service->start();
  auto advertising=BLEDevice::getAdvertising(); advertising->addServiceUUID(SERVICE);
  advertising->setScanResponse(true); BLEDevice::startAdvertising();
}
void loop() {
  if(!incoming) { delay(100); return; }
  if(linkChanged.exchange(false) || queueError.load()) {
    bool bad=queueError.exchange(false);
    xQueueReset(incoming); used=0; overflow=false; heartbeatSeen=false;
    if(active()) { fault="HEARTBEAT_TIMEOUT"; finish(FAULT,"INTERRUPTED","HEARTBEAT_TIMEOUT"); }
    if(!connected) BLEDevice::startAdvertising();
    if(bad) { fault="INVALID_MESSAGE"; finish(FAULT,"INTERRUPTED","INVALID_MESSAGE"); }
  }
  tick();
  Chunk chunk;
  for(unsigned n=0;n<8 && connected && !linkChanged && !queueError && xQueueReceive(incoming,&chunk,0)==pdTRUE;n++) {
    for(unsigned j=0;j<chunk.size;j++) {
      char c=chunk.bytes[j];
      if(c=='\n') {
        if(overflow) reply("","",0,false,"FRAME_TOO_LONG",false);
        else if(used) { line[used]='\0'; process(); }
        used=0; overflow=false;
      } else if(c!='\r' && !overflow) {
        if(used<sizeof(line)-1) line[used++]=c; else overflow=true;
      }
    }
  }
  if(connected && millis()-lastStatus>=STATUS_INTERVAL) status();
  delay(1);
}
