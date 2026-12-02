import { useSyncExternalStore } from 'react';
import { apiGateway } from '../services/apiGateway';
export function useDeviceStatus() { return useSyncExternalStore(apiGateway.subscribe, apiGateway.getSnapshot); }
