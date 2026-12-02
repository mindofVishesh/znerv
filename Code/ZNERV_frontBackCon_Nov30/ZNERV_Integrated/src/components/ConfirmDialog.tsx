import { useEffect,useRef } from 'react';
export function ConfirmDialog({title,description,onCancel,onConfirm}:{title:string;description:string;onCancel:()=>void;onConfirm:()=>void}){
 const ref=useRef<HTMLDialogElement>(null);
 useEffect(()=>{const el=ref.current;el?.showModal();return()=>{if(el?.open)el.close();};},[]);
 return <dialog ref={ref} className="confirm-dialog" aria-labelledby="confirm-title" aria-describedby="confirm-details" onCancel={e=>{e.preventDefault();onCancel();}}><h2 id="confirm-title">{title}</h2><p id="confirm-details">{description}</p><div className="dialog-actions"><button className="button button-secondary" onClick={onCancel} autoFocus>Cancel</button><button className="button button-secondary" onClick={onConfirm}>Confirm</button></div></dialog>;
}
