import { useEffect, useState } from 'react';
import { sessionRecordStore } from './records/backendRecords';
import { apiGateway } from './services/apiGateway';
import { Header } from './components/Header';
import { HistoryPage } from './pages/HistoryPage';
import { SessionPage } from './pages/SessionPage';

function Dashboard() {
  useEffect(() => apiGateway.startPolling(), []);
  useEffect(() => sessionRecordStore.startPolling(), []);
  const [section, setSection] = useState<'session' | 'history' | 'diagnostics'>('session');
  return <div className="app-frame"><Header section={section} onNavigate={setSection} />{section === 'session' ? <SessionPage /> : section === 'history' ? <HistoryPage /> : <main className='page-shell'><h1>Diagnostics</h1><p>Direct Bluetooth bench mode does not provide current sensing or authenticated diagnostic logs. Use the ESP32 Serial Monitor for device-side debug output, and measure DAC VOUT separately with a meter.</p></main>}</div>;
}

export default function App() { return <Dashboard />; }
