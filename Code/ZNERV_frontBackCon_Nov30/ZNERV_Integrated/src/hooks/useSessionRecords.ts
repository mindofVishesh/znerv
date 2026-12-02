import { useSyncExternalStore } from 'react';
import { sessionRecordStore } from '../records/backendRecords';
export function useSessionRecords() { return useSyncExternalStore(sessionRecordStore.subscribe, sessionRecordStore.getSnapshot); }
