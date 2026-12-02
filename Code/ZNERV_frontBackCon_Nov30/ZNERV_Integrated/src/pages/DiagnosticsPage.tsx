import { useEffect, useState } from 'react';

type Diagnostic = {id:number; observedAt:string; code:string; severity:string; source:string; sessionId:string|null; details:Record<string,unknown>};
type Page = {items:Diagnostic[]; nextBefore:number|null};
export function DiagnosticsPage() {
  const [severity,setSeverity]=useState('');
  const [page,setPage]=useState<Page|null>(null);
  const [error,setError]=useState('');
  const [refresh,setRefresh]=useState(0);
  const [before,setBefore]=useState<number|null>(null);
  useEffect(()=>{
    const controller=new AbortController();
    const params=new URLSearchParams({limit:'50'});
    if(severity) params.set('severity',severity);
    if(before!==null) params.set('before',String(before));
    setError(''); setPage(null);
    fetch('/api/diagnostics?'+params,{signal:controller.signal,cache:'no-store'})
      .then(r=>{if(!r.ok) throw new Error('Diagnostics unavailable'); return r.json() as Promise<Page>;})
      .then(data=>{if(!controller.signal.aborted) setPage(data);})
      .catch(()=>{if(!controller.signal.aborted) setError('Unable to load diagnostic records.');});
    return ()=>controller.abort();
  },[severity,refresh,before]);
  return <main id="main-content" className="page-shell" tabIndex={-1}>
    <h1>Device diagnostics</h1><p>Simulation and communication observations only. Electrical fault monitoring is unavailable.</p>
    <div className="diagnostic-controls"><label>Severity <select value={severity} onChange={e=>{setSeverity(e.target.value);setBefore(null);}}><option value="">All</option><option value="info">Information</option><option value="warning">Warning</option><option value="error">Error</option></select></label>
    <button type="button" onClick={()=>{setBefore(null);setRefresh(n=>n+1);}}>Refresh latest</button></div>
    <button type="button" disabled={!page} onClick={()=>{if(!page)return;const url=URL.createObjectURL(new Blob([JSON.stringify(page.items,null,2)],{type:'application/json'}));const a=document.createElement('a');a.href=url;a.download='znerv-diagnostics-page.json';a.click();URL.revokeObjectURL(url);}}>Export displayed records (JSON)</button>
    <button type="button" onClick={async()=>{try{const r=await fetch('/api/diagnostics/export',{cache:'no-store'});if(!r.ok)throw Error();const url=URL.createObjectURL(await r.blob());const a=document.createElement('a');a.href=url;a.download='znerv-diagnostics.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);}catch{setError('Full diagnostic export failed.');}}}>Export all diagnostics (JSON)</button>
    {error?<p role="alert">{error}</p>:!page?<p role="status">Loading diagnostics…</p>:page.items.length===0?<p>No matching records.</p>:<ul className="diagnostic-list">{page.items.map(item=><li key={item.id}><strong>{item.code.replaceAll('_',' ')}</strong><p>{item.severity.toUpperCase()} · {item.source} · {new Date(item.observedAt).toLocaleString()}</p>{item.sessionId&&<p>Session: {item.sessionId}</p>}<details><summary>Technical details</summary><pre>{JSON.stringify(item.details,null,2)}</pre></details></li>)}</ul>}
    {page?.nextBefore!=null&&<button type="button" onClick={()=>setBefore(page.nextBefore)}>Older records</button>}
    {before!==null&&<button type="button" onClick={()=>setBefore(null)}>Return to latest</button>}
  </main>;
}
