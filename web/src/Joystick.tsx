import { useRef } from 'react';

export interface StickState {
  x: number; // -1..1
  y: number; // -1..1, down positive
}

interface Props {
  onChange(s: StickState): void;
  onStart?(): void;
}

// Analog thumbstick for touch and mouse, like the joystick module on the device.
export function Joystick({ onChange, onStart }: Props) {
  const baseRef = useRef<HTMLDivElement>(null);
  const knobRef = useRef<HTMLDivElement>(null);
  const active = useRef<number | null>(null);

  const update = (clientX: number, clientY: number) => {
    const base = baseRef.current!;
    const r = base.getBoundingClientRect();
    const radius = r.width / 2;
    let dx = (clientX - (r.left + radius)) / radius;
    let dy = (clientY - (r.top + radius)) / radius;
    const len = Math.hypot(dx, dy);
    if (len > 1) {
      dx /= len;
      dy /= len;
    }
    const dead = 0.15;
    const out = {
      x: Math.abs(dx) < dead ? 0 : dx,
      y: Math.abs(dy) < dead ? 0 : dy,
    };
    knobRef.current!.style.transform = `translate(${dx * 42}%, ${dy * 42}%)`;
    onChange(out);
  };

  const release = () => {
    active.current = null;
    knobRef.current!.style.transform = 'translate(0, 0)';
    onChange({ x: 0, y: 0 });
  };

  return (
    <div
      ref={baseRef}
      className="stick"
      role="slider"
      aria-label="Joystick"
      aria-valuenow={0}
      onPointerDown={(e) => {
        if (active.current !== null) return;
        active.current = e.pointerId;
        e.currentTarget.setPointerCapture(e.pointerId);
        onStart?.();
        update(e.clientX, e.clientY);
      }}
      onPointerMove={(e) => {
        if (e.pointerId === active.current) update(e.clientX, e.clientY);
      }}
      onPointerUp={(e) => e.pointerId === active.current && release()}
      onPointerCancel={(e) => e.pointerId === active.current && release()}
    >
      <div ref={knobRef} className="stick-knob" />
    </div>
  );
}
