/**
 * Direct browser-to-ESP32 BLE adapter for the verified ZNERV-BENCH sketch.
 *
 * Protocol from ZNERV_Final_BLE_Integration.ino:
 * service a2e50600..., writes "HEARTBEAT", "MODE:2.5", "START", "STOP", "ESTOP", "RESET";
 * notification CSV: stateCode,modeIndex,remainingSeconds,nominalCurrentMa,commandedDacMv.
 *
 * The firmware sends NO command ACKs, no actual current measurement, and no
 * confirmation of physical output shutdown. Write success alone is NOT accepted.
 */
import { INITIAL_DEVICE_STATUS, SESSION_SECONDS, type DeviceStatus, type SessionPhase } from '../domain/session.ts';
import { CURRENT_TARGETS_MA, isCurrentTargetMa, type CurrentTargetMa } from '../domain/currentTargets.ts';
import { sessionRecordStore } from '../records/backendRecords.ts';

const SERVICE = 'a2e50600-7b6f-4d7e-9e00-b34ec3f2c130';
const COMMAND = 'a2e50601-7b6f-4d7e-9e00-b34ec3f2c130';
const STATUS = 'a2e50602-7b6f-4d7e-9e00-b34ec3f2c130';
const PHASES: Record<string,SessionPhase> = {
  I:'idle', U:'ramp-up', H:'active', D:'ramp-down', G:'ramp-down', E:'fault', F:'fault'
};

type Outcome = 'accepted'|'rejected'|'unknown';
type BLECharacteristic = {
  writeValueWithResponse(value: BufferSource): Promise<void>;
  readValue(): Promise<DataView>;
  startNotifications(): Promise<BLECharacteristic>;
  addEventListener(type:string, listener:(ev:Event)=>void): void;
  removeEventListener(type:string, listener:(ev:Event)=>void): void;
  value?: DataView;
};
type BLEService = {getCharacteristic(uuid:string):Promise<BLECharacteristic>};
type BLEServer = {getPrimaryService(uuid:string):Promise<BLEService>};
type BLEDevice = {
  name?:string;
  gatt?: {connected:boolean; connect():Promise<BLEServer>;disconnect():void};
  addEventListener(type:string, listener:()=>void):void;
  removeEventListener(type:string, listener:()=>void):void;
};
type BLEApi = {requestDevice(options:unknown):Promise<BLEDevice>};

class BluetoothGateway {
  private status:DeviceStatus={...INITIAL_DEVICE_STATUS};
  private listeners=new Set<()=>void>();
  private bleDevice:BLEDevice|null=null;
  private writeChar:BLECharacteristic|null=null;
  private statusChar:BLECharacteristic|null=null;
  private heartbeatTimer:ReturnType<typeof setInterval>|null=null;
  private staleTimer:ReturnType<typeof setInterval>|null=null;
  private lastNotification=0;
  private lastModeIndex=2;
  private lastRawCode='I';
  private epoch=0;
  private opQueue:Promise<void>=Promise.resolve();
  private busy=false;
  private phaseBefore='unknown';
  private lastRemaining=SESSION_SECONDS.total;
  private sessionId:string|null=null;
  private sessionStart=0;

  getSnapshot=()=>this.status;
  subscribe=(fn:()=>void)=>{this.listeners.add(fn); return ()=>{this.listeners.delete(fn);};};
  private publish(s:DeviceStatus) {
    this.status=s;
    sessionRecordStore.ingest(s);
    for(const fn of this.listeners) fn();
  }

  private disconnected=()=>{
    this.epoch++;
    this.closeTimers();
    this.writeChar=null;this.statusChar=null;this.bleDevice=null;
    this.publish({...INITIAL_DEVICE_STATUS,connection:'not-connected',phase:'unknown',
      faultMessage:'Bluetooth disconnected. Physical output status cannot be verified.'});
  };
  private closeTimers(){
    if(this.heartbeatTimer!==null)clearInterval(this.heartbeatTimer);
    if(this.staleTimer!==null)clearInterval(this.staleTimer);
    this.heartbeatTimer=null;this.staleTimer=null;
  }
  private onNotification=(evt:Event)=>{
    const value=(evt.target as unknown as BLECharacteristic).value;
    if(value)this.parse(value);
  };
  private parse(value:DataView){
    const csv=new TextDecoder().decode(value);
    const parts=csv.trim().split(',');
    if(parts.length!==5)return;
    const [code,indexText,remainingText,nominalText,voltageText]=parts;
    if(!(code in PHASES))return;
    const idx=Number(indexText), remaining=Number(remainingText), nominal=Number(nominalText), millivolts=Number(voltageText);
    if(!Number.isInteger(idx)||idx<0||idx>5||!Number.isInteger(remaining)||remaining<0||remaining>1260
      ||!Number.isFinite(nominal)||nominal<0||nominal>4.1||!Number.isFinite(millivolts)||millivolts<0||millivolts>401)return;
    this.lastModeIndex=idx;
    this.lastNotification=Date.now();
    let phase=PHASES[code];
    const old=this.phaseBefore;
    const priorRawCode=this.lastRawCode;
    this.lastRawCode=code;
    if(code==='U' && old!=='ramp-up' && old!=='active' && old!=='ramp-down'){
      this.sessionStart=Date.now();this.sessionId=`ble-${this.sessionStart}`;
    }
    // The compact BLE status does NOT contain an end event or session ID.
    // Infer *only* a likely full completion when the final ramp-down reached its end.
    if(code==='I' && (old==='ramp-down'||old==='active'||old==='ramp-up')){
      phase=priorRawCode==='G' ? 'interrupted' : (priorRawCode==='D' && this.lastRemaining<=2) ? 'completed' : 'unknown';
    }
    this.phaseBefore=phase;
    this.lastRemaining=remaining;
    const active=['ramp-up','active','ramp-down'].includes(phase);
    const elapsed=active && code==='G' ? (this.status.elapsedSeconds ?? Math.min(SESSION_SECONDS.total, Math.floor((Date.now()-this.sessionStart)/1000))) : active ? SESSION_SECONDS.total-remaining : phase==='completed' ? SESSION_SECONDS.total : null;
    this.publish({
      connection:phase==='fault'?'fault':'connected',
      phase,ready:code==='I',provenance:'device-reported',
      lastUpdatedAt:new Date().toISOString(),
      remainingSeconds:code==='I' ? SESSION_SECONDS.total : remaining,
      elapsedSeconds:elapsed,
      sessionId:this.sessionId,
      requestedCurrentMa:active||phase==='completed'||phase==='interrupted' ? CURRENT_TARGETS_MA[idx] : null,
      faultMessage:code==='E'?'Controller reports ESTOP. Physical output is not independently verified.'
        :code==='F'?'ESP32 reports a fault. Disconnect bench power and inspect hardware.':null,
    });
  }

  async connect(){
    if(this.writeChar)return;
    const ble=(navigator as Navigator & {bluetooth?:BLEApi}).bluetooth;
    if(!ble){this.publish({...INITIAL_DEVICE_STATUS,connection:'not-connected',faultMessage:'Web Bluetooth requires Chrome/Edge on localhost or HTTPS.'});return;}
    this.publish({...INITIAL_DEVICE_STATUS,connection:'connecting',faultMessage:null});
    try{
      const device=await ble.requestDevice({filters:[{name:'ZNERV-BENCH'}],optionalServices:[SERVICE]});
      this.bleDevice=device;
      device.addEventListener('gattserverdisconnected',this.disconnected);
      const server=await device.gatt?.connect();
      if(!server)throw new Error('GATT unavailable');
      const service=await server.getPrimaryService(SERVICE);
      this.writeChar=await service.getCharacteristic(COMMAND);
      this.statusChar=await service.getCharacteristic(STATUS);
      this.statusChar.addEventListener('characteristicvaluechanged',this.onNotification);
      await this.statusChar.startNotifications();
      this.phaseBefore='unknown';this.sessionId=null;
      this.parse(await this.statusChar.readValue());
      if(this.status.connection!=='connected' && this.status.connection!=='fault') throw new Error('No valid ESP32 status');
      this.heartbeatTimer=setInterval(()=>{void this.write('HEARTBEAT').catch(()=>this.markStale());},1500);
      this.staleTimer=setInterval(()=>{
        if(this.writeChar && Date.now()-this.lastNotification>3000) this.markStale();
      },1000);
      await this.write('HEARTBEAT');
    }catch(e){
      const message=e instanceof Error?e.message:String(e);
      this.disconnect();
      this.publish({...INITIAL_DEVICE_STATUS,connection:'not-connected',faultMessage:`BLE connection failed: ${message}`});
    }
  }

  disconnect(){
    this.epoch++;
    this.closeTimers();
    const device=this.bleDevice;
    if(this.statusChar)this.statusChar.removeEventListener('characteristicvaluechanged',this.onNotification);
    this.writeChar=null;this.statusChar=null;this.bleDevice=null;
    try{device?.gatt?.disconnect();}catch{/* may already be disconnected */}
    this.publish({...INITIAL_DEVICE_STATUS,connection:'not-connected',faultMessage:'Bluetooth disconnected. Physical output cannot be inferred.'});
  }
  private markStale(){
    if(this.status.connection==='stale')return;
    this.publish({...this.status,connection:'stale',phase:'unknown',ready:false,
      remainingSeconds:null,faultMessage:'Bluetooth status stale. Physical output status unknown.'});
  }
  private write(command:string):Promise<void>{
    const generation=this.epoch;
    const job=this.opQueue.catch(()=>{}).then(async()=>{
      if(generation!==this.epoch||!this.writeChar)throw new Error('Not connected');
      await this.writeChar.writeValueWithResponse(new TextEncoder().encode(command));
    });
    this.opQueue=job.catch(()=>{});
    return job;
  }
  startPolling(){return ()=>{};} // Notifications are pushed from the ESP32.
  async refresh(){
    const ch=this.statusChar;
    if(!ch)return;
    try{this.parse(await ch.readValue());}catch{this.markStale();}
  }
  private async waitFor(predicate:(s:DeviceStatus)=>boolean,timeoutMs=4500):Promise<boolean>{
    if(predicate(this.status))return true;
    return new Promise(resolve=>{
      let ended=false;
      let timer:ReturnType<typeof setTimeout>;
      const done=(value:boolean)=>{
        if(ended)return;ended=true;clearTimeout(timer);this.listeners.delete(onChange);resolve(value);
      };
      const onChange=()=>{if(predicate(this.status))done(true);
        else if(this.status.connection==='not-connected'||this.status.connection==='stale')done(false);};
      this.listeners.add(onChange);
      timer=setTimeout(()=>done(false),timeoutMs);
    });
  }
  async requestStart(target:CurrentTargetMa):Promise<Outcome>{
    if(this.busy||!this.writeChar||!isCurrentTargetMa(target)||!['idle','completed','interrupted'].includes(this.status.phase)||!this.status.ready)return 'rejected';
    this.busy=true;
    try {
      // Mode selection must be confirmed by a device STATUS notification.
      await this.write(`MODE:${target.toFixed(1)}`);
      const selected=await this.waitFor(s=>['idle','completed','interrupted'].includes(s.phase)&&this.lastModeIndex===CURRENT_TARGETS_MA.indexOf(target));
      if(!selected)return 'unknown';
      await this.write('START');
      return await this.waitFor(s=>s.phase==='ramp-up'||s.phase==='active')?'accepted':'unknown';
    }catch{return 'unknown';}
    finally{this.busy=false;}
  }
  async requestStop():Promise<Outcome>{
    if(this.busy||!this.writeChar||!['ramp-up','active','ramp-down'].includes(this.status.phase))return 'rejected';
    this.busy=true;
    try{await this.write('STOP');return await this.waitFor(s=>s.phase==='ramp-down'&&this.lastRawCode==='G')?'accepted':'unknown';}
    catch{return 'unknown';}finally{this.busy=false;}
  }
  async emergencyStop():Promise<Outcome>{
    if(!this.writeChar)return 'unknown';
    try{await this.write('ESTOP');return await this.waitFor(s=>s.phase==='fault')?'accepted':'unknown';}
    catch{return 'unknown';}
  }
  async reset():Promise<Outcome>{
    if(!this.writeChar ||this.status.phase!=='fault')return 'rejected';
    try{await this.write('RESET');return await this.waitFor(s=>s.phase==='idle')?'accepted':'unknown';}
    catch{return 'unknown';}
  }
}
export const apiGateway=new BluetoothGateway();
