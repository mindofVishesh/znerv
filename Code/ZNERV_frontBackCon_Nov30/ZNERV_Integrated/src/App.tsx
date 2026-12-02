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
  return <div className="app-frame"><Header section={section} onNavigate={setSection} />{section === 'session' ? <SessionPage /> : section === 'history' ? <HistoryPage /> : <main className='page-shell'><h1>Diagnostics</h1><p>Use the ESP32 Serial Monitor to view device diagnostic messages.</p></main>}</div>;
}

export default function App() { return <Dashboard />; }
