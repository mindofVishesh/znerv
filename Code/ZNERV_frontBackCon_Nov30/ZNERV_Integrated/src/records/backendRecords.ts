/** Browser-local demo records for direct Web Bluetooth mode.
 * No Python backend is required. Data stays on this browser, is not verified
 * device output, and must not be used as a clinical record.
 */
import { SessionRecordStore, type MoodChoice } from './sessionRecords.ts';
import type { DeviceStatus } from '../domain/session.ts';

const underlying=new SessionRecordStore(typeof localStorage!=='undefined'?localStorage:undefined);
let version=0;
let cachedSnapshot = { ...underlying.getSnapshot(), error:null as string|null, loading:false, _version:0 };
const listeners=new Set<()=>void>();
underlying.subscribe(()=>{version++;cachedSnapshot={...underlying.getSnapshot(),error:null,loading:false,_version:version};for(const fn of listeners)fn();});
export const sessionRecordStore={
  subscribe:(fn:()=>void)=>{listeners.add(fn);return ()=>{listeners.delete(fn);};},
  getSnapshot:()=>cachedSnapshot,
  ingest:(s:DeviceStatus)=>underlying.ingest(s),
  setBeforeMood:async (mood:MoodChoice|null)=>{underlying.setBeforeMood(mood);},
  setAfterMood:async (id:string,mood:MoodChoice|null)=>{underlying.setAfterMood(id,mood);},
  startPolling:()=>()=>{},
};
