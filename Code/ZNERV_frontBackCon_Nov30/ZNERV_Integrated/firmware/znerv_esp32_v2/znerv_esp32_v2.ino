/* ZNERV protocol prototype, based on esp32nov26.ino.
 * SIMULATION ONLY: no GPIO, Wire, DAC or electrical output operations.
 * Requires ArduinoJson 7.x. Disconnect stimulation assembly before testing.
 */
#include <Arduino.h>
#include <ArduinoJson.h>
#include <math.h>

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
void send(JsonDocument& d) { serializeJson(d, Serial); Serial.println(); }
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
  String response; serializeJson(d,response); Serial.println(response);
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
    if(e.command==cmd && e.target==requested) Serial.println(e.response);
    else reply(id,cmd,requested,false,"COMMAND_ID_CONFLICT",false);
    return;
  }
  if(cmd=="PING" || cmd=="HEARTBEAT") {
    if(cmd=="HEARTBEAT") { lastHeartbeat=millis(); heartbeatSeen=true; }
    reply(id,cmd,requested,true,cmd=="PING"?"PONG":"HEARTBEAT_OK",false);
  } else if(cmd=="STATUS") status(id);
  else if(cmd=="GET_INFO") {
    JsonDocument info; info["type"]="INFO"; info["commandId"]=id; info["firmwareVersion"]="2.0.0-sim";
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
void setup() { Serial.begin(115200); status(); }
void loop() {
  tick();
  for(unsigned n=0;n<128 && Serial.available();n++) {
    char c=Serial.read();
    if(c=='\n') {
      if(overflow) reply("","",0,false,"FRAME_TOO_LONG",false);
      else if(used) { line[used]='\0'; process(); }
      used=0; overflow=false;
    } else if(c!='\r' && !overflow) {
      if(used<sizeof(line)-1) line[used++]=c; else overflow=true;
    }
  }
  if(millis()-lastStatus>=STATUS_INTERVAL) status();
}
