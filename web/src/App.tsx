import { useEffect, useRef, useState, type MouseEvent, type PointerEvent } from 'react';
import { clearSave, Controls, Engine, FPS, SCREEN_H, SCREEN_W } from './engine';
import { Joystick, StickState } from './Joystick';

// LCD looks. Each pixel is drawn as a square with a 1px gap, like real glass.
const PALETTES = {
  blue: { name: 'Blue', bg: [31, 59, 200], off: [36, 68, 210], on: [234, 242, 255] },
  green: { name: 'Yellow-green', bg: [151, 178, 58], off: [163, 190, 66], on: [28, 42, 16] },
  oled: { name: 'White on black', bg: [0, 0, 0], off: [10, 10, 10], on: [244, 244, 244] },
} as const;
type PaletteKey = keyof typeof PALETTES;

const SCALE = 5; // internal canvas pixels per LCD pixel

let enginePromise: Promise<Engine> | null = null;
const loadEngine = () =>
  (enginePromise ??= Engine.load(`${import.meta.env.BASE_URL}skyletters.wasm`));

function readPref<T extends string>(key: string, fallback: T): T {
  try {
    return (localStorage.getItem(key) as T) ?? fallback;
  } catch {
    return fallback;
  }
}
function writePref(key: string, value: string) {
  try {
    localStorage.setItem(key, value);
  } catch {
    /* ignore */
  }
}

export default function App() {
  const canvasRef = useRef<HTMLCanvasElement>(null);
  const engineRef = useRef<Engine | null>(null);
  const stick = useRef<StickState>({ x: 0, y: 0 });
  const buttons = useRef({ a: false, b: false });
  const keys = useRef(new Set<string>());

  const [error, setError] = useState<string | null>(null);
  const [palette, setPalette] = useState<PaletteKey>(() => {
    const p = readPref<string>('skyletters.palette', 'blue');
    return p in PALETTES ? (p as PaletteKey) : 'blue';
  });
  const [muted, setMuted] = useState(() => readPref<string>('skyletters.muted', '0') === '1');
  const [god, setGod] = useState(false);
  const [confirmReset, setConfirmReset] = useState(false);
  const [pressed, setPressed] = useState({ a: false, b: false });
  const paletteRef = useRef(palette);
  paletteRef.current = palette;

  // Keyboard
  useEffect(() => {
    const GAME_KEYS = new Set([
      'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'KeyW', 'KeyA', 'KeyS', 'KeyD',
      'KeyZ', 'KeyJ', 'Space', 'KeyX', 'KeyK', 'Backspace',
    ]);
    const down = (e: KeyboardEvent) => {
      if (!GAME_KEYS.has(e.code)) return;
      e.preventDefault();
      keys.current.add(e.code);
      engineRef.current?.buzzer.unlock();
    };
    const up = (e: KeyboardEvent) => keys.current.delete(e.code);
    const blur = () => keys.current.clear();
    window.addEventListener('keydown', down);
    window.addEventListener('keyup', up);
    window.addEventListener('blur', blur);
    return () => {
      window.removeEventListener('keydown', down);
      window.removeEventListener('keyup', up);
      window.removeEventListener('blur', blur);
    };
  }, []);

  // Game loop: fixed 30 fps simulation, drawn on animation frames.
  useEffect(() => {
    let raf = 0;
    let cancelled = false;
    const ctx = canvasRef.current!.getContext('2d')!;
    const img = ctx.createImageData(SCREEN_W * SCALE, SCREEN_H * SCALE);

    const controls = (): Controls => {
      const k = keys.current;
      const has = (...c: string[]) => c.some((x) => k.has(x));
      let x = (has('ArrowRight', 'KeyD') ? 1 : 0) - (has('ArrowLeft', 'KeyA') ? 1 : 0);
      let y = (has('ArrowDown', 'KeyS') ? 1 : 0) - (has('ArrowUp', 'KeyW') ? 1 : 0);
      if (x === 0 && y === 0) ({ x, y } = stick.current);
      return {
        x,
        y,
        a: buttons.current.a || has('KeyZ', 'KeyJ', 'Space'),
        b: buttons.current.b || has('KeyX', 'KeyK', 'Backspace'),
      };
    };

    const render = (frame: Uint8Array) => {
      const p = PALETTES[paletteRef.current];
      const d = img.data;
      const w = SCREEN_W * SCALE;
      for (let i = 0; i < d.length; i += 4) {
        d[i] = p.bg[0];
        d[i + 1] = p.bg[1];
        d[i + 2] = p.bg[2];
        d[i + 3] = 255;
      }
      for (let y = 0; y < SCREEN_H; y++) {
        const page = (y >> 3) * SCREEN_W;
        const bit = 1 << (y & 7);
        for (let x = 0; x < SCREEN_W; x++) {
          const c = frame[page + x] & bit ? p.on : p.off;
          for (let j = 0; j < SCALE - 1; j++) {
            let o = ((y * SCALE + j) * w + x * SCALE) * 4;
            for (let i = 0; i < SCALE - 1; i++, o += 4) {
              d[o] = c[0];
              d[o + 1] = c[1];
              d[o + 2] = c[2];
            }
          }
        }
      }
      ctx.putImageData(img, 0, 0);
    };

    loadEngine()
      .then((engine) => {
        if (cancelled) return;
        engineRef.current = engine;
        engine.setMuted(muted);
        const step = 1000 / FPS;
        let last = performance.now();
        let acc = 0;
        const loop = (now: number) => {
          acc = Math.min(acc + (now - last), 200);
          last = now;
          while (acc >= step) {
            engine.tick(controls());
            acc -= step;
          }
          render(engine.frame());
          raf = requestAnimationFrame(loop);
        };
        raf = requestAnimationFrame(loop);
      })
      .catch((e: unknown) => setError(String(e)));

    return () => {
      cancelled = true;
      cancelAnimationFrame(raf);
    };
  }, []);

  useEffect(() => {
    engineRef.current?.setMuted(muted);
    writePref('skyletters.muted', muted ? '1' : '0');
  }, [muted]);
  useEffect(() => engineRef.current?.setGod(god), [god]);
  useEffect(() => writePref('skyletters.palette', palette), [palette]);

  const press = (btn: 'a' | 'b', down: boolean) => {
    buttons.current[btn] = down;
    setPressed((p) => ({ ...p, [btn]: down }));
    if (down) engineRef.current?.buzzer.unlock();
  };

  const buttonProps = (btn: 'a' | 'b') => ({
    className: `btn btn-${btn}${pressed[btn] ? ' is-down' : ''}`,
    onPointerDown: (e: PointerEvent) => {
      e.currentTarget.setPointerCapture(e.pointerId);
      press(btn, true);
    },
    onPointerUp: () => press(btn, false),
    onPointerCancel: () => press(btn, false),
    onContextMenu: (e: MouseEvent) => e.preventDefault(),
  });

  return (
    <main className="page">
      <div className="device">
        <div className="bezel">
          <div className="bezel-label">
            <span className="led" /> SKY LETTERS
          </div>
          <canvas
            ref={canvasRef}
            className="lcd"
            width={SCREEN_W * SCALE}
            height={SCREEN_H * SCALE}
            aria-label="Game screen"
          />
          {error && <p className="error">Could not start the game: {error}</p>}
        </div>

        <div className="controls">
          <Joystick
            onChange={(s) => (stick.current = s)}
            onStart={() => engineRef.current?.buzzer.unlock()}
          />
          <div className="buttons">
            <button type="button" aria-label="B (back)" {...buttonProps('b')}>
              B
            </button>
            <button type="button" aria-label="A (fire / select)" {...buttonProps('a')}>
              A
            </button>
          </div>
        </div>
      </div>

      <details className="dev">
        <summary>Test panel</summary>
        <div className="dev-body">
          <label>
            Screen
            <select value={palette} onChange={(e) => setPalette(e.target.value as PaletteKey)}>
              {Object.entries(PALETTES).map(([k, p]) => (
                <option key={k} value={k}>
                  {p.name}
                </option>
              ))}
            </select>
          </label>
          <label className="check">
            <input type="checkbox" checked={muted} onChange={(e) => setMuted(e.target.checked)} />
            Mute
          </label>
          <label className="check">
            <input type="checkbox" checked={god} onChange={(e) => setGod(e.target.checked)} />
            Invincible
          </label>
          {confirmReset ? (
            <span className="reset">
              Erase all progress?
              <button
                type="button"
                className="danger"
                onClick={() => {
                  clearSave();
                  location.reload();
                }}
              >
                Erase
              </button>
              <button type="button" onClick={() => setConfirmReset(false)}>
                Cancel
              </button>
            </span>
          ) : (
            <button type="button" onClick={() => setConfirmReset(true)}>
              Reset save
            </button>
          )}
        </div>
        <p className="keys">
          Keyboard: arrows/WASD = stick · Z/Space = A · X/Backspace = B
        </p>
      </details>
    </main>
  );
}
