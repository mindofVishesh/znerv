import { useEffect, useRef } from 'react';

interface StopDialogProps { onCancel: () => void; onConfirm: () => void; }
export function StopDialog({ onCancel, onConfirm }: StopDialogProps) {
  const dialog = useRef<HTMLDialogElement>(null);
  useEffect(() => {
    const element = dialog.current;
    if (!element) return;
    element.showModal();
    return () => { if (element.open) element.close(); };
  }, []);
  return <dialog ref={dialog} className="confirm-dialog" aria-labelledby="stop-dialog-title" aria-describedby="stop-dialog-details" onCancel={event => { event.preventDefault(); onCancel(); }}>
    <h2 id="stop-dialog-title">Stop session?</h2>
    <p id="stop-dialog-details">Regular Stop gradually ramps the commanded output down to zero over 30 seconds. Emergency Stop (ESTOP) requests zero immediately, without waiting for the ramp-down.</p>
    <div className="dialog-actions">
      <button type="button" className="button button-secondary" onClick={onCancel}>Keep session running</button>
      <button type="button" className="button button-stop" onClick={onConfirm}>Confirm stop (30s ramp-down)</button>
    </div>
  </dialog>;
}
