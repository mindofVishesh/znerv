import { useDeviceStatus } from '../hooks/useDeviceStatus.ts';
import { apiGateway } from '../services/apiGateway.ts';
export function ConnectionControls(){
  const s=useDeviceStatus();
  const connected=['connected','fault','stale'].includes(s.connection);
  return <div className="demo-controls">
    <h3>Bluetooth connection</h3>
    <p>Direct Web Bluetooth connection to the ESP32 named <strong>ZNERV-BENCH</strong>. No Python server required.</p>
    {!connected
      ? <button type="button" className="button button-secondary" onClick={()=>void apiGateway.connect()} disabled={s.connection==='connecting'}>{s.connection==='connecting'?'Connecting…':'Connect Bluetooth'}</button>
      : <button type="button" className="button button-secondary" onClick={()=>apiGateway.disconnect()}>Disconnect Bluetooth</button>}
    <p role="status">{s.connection==='connected'?'Receiving device notifications':s.connection==='fault'?'ESP32 reports fault/ESTOP':s.connection==='stale'?'Telemetry stale — device state unknown':s.connection==='connecting'?'Opening Bluetooth device chooser':'Not connected'}</p>
  </div>;
}
