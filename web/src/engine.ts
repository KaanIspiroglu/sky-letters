// Loads the C++ game (compiled to WebAssembly) and provides the platform it
// needs: time, save storage (localStorage) and a square-wave buzzer (WebAudio).

export const SCREEN_W = 192;
export const SCREEN_H = 64;
export const FPS = 30;
const SAVE_KEY = 'skyletters.save.v1';

interface Exports {
  memory: WebAssembly.Memory;
  __wasm_call_ctors(): void;
  sky_init(): void;
  sky_tick(x: number, y: number, a: number, b: number): void;
  sky_draw(): number;
  sky_set_muted(m: number): void;
  sky_set_god(g: number): void;
}

export interface Controls {
  x: number; // -1..1
  y: number; // -1..1 (down positive)
  a: boolean;
  b: boolean;
}

class Buzzer {
  private ctx: AudioContext | null = null;
  private osc: OscillatorNode | null = null;
  private gain: GainNode | null = null;

  // Browsers only allow audio after a user gesture.
  unlock() {
    if (this.ctx) {
      void this.ctx.resume();
      return;
    }
    try {
      this.ctx = new AudioContext();
      this.gain = this.ctx.createGain();
      this.gain.gain.value = 0;
      this.gain.connect(this.ctx.destination);
      this.osc = this.ctx.createOscillator();
      this.osc.type = 'square';
      this.osc.connect(this.gain);
      this.osc.start();
    } catch {
      this.ctx = null;
    }
  }

  tone(hz: number) {
    if (!this.ctx || !this.osc || !this.gain) return;
    const t = this.ctx.currentTime;
    if (hz > 0) {
      this.osc.frequency.setValueAtTime(hz, t);
      this.gain.gain.setValueAtTime(0.04, t);
    } else {
      this.gain.gain.setValueAtTime(0, t);
    }
  }
}

function loadSaveBytes(): Uint8Array | null {
  try {
    const s = localStorage.getItem(SAVE_KEY);
    if (!s) return null;
    return Uint8Array.from(atob(s), (c) => c.charCodeAt(0));
  } catch {
    return null;
  }
}

function storeSaveBytes(bytes: Uint8Array) {
  try {
    let s = '';
    bytes.forEach((b) => (s += String.fromCharCode(b)));
    localStorage.setItem(SAVE_KEY, btoa(s));
  } catch {
    /* storage unavailable (private mode): progress just isn't kept */
  }
}

export function clearSave() {
  try {
    localStorage.removeItem(SAVE_KEY);
  } catch {
    /* ignore */
  }
}

export class Engine {
  readonly buzzer = new Buzzer();
  private ex!: Exports;
  private start = performance.now();

  static async load(url: string): Promise<Engine> {
    const engine = new Engine();
    const mem = () => engine.ex.memory.buffer;
    const env = {
      js_millis: () => Math.floor(performance.now() - engine.start) >>> 0,
      js_load: (ptr: number, len: number) => {
        const bytes = loadSaveBytes();
        if (!bytes || bytes.length !== len) return 0;
        new Uint8Array(mem(), ptr, len).set(bytes);
        return 1;
      },
      js_save: (ptr: number, len: number) => storeSaveBytes(new Uint8Array(mem(), ptr, len).slice()),
      js_tone: (hz: number) => engine.buzzer.tone(hz),
    };
    const resp = await fetch(url);
    const { instance } = await WebAssembly.instantiateStreaming(resp, { env }).catch(async () => {
      // Fallback for servers that don't send application/wasm.
      const r = await fetch(url);
      return WebAssembly.instantiate(await r.arrayBuffer(), { env });
    });
    engine.ex = instance.exports as unknown as Exports;
    engine.ex.__wasm_call_ctors();
    engine.ex.sky_init();
    return engine;
  }

  tick(c: Controls) {
    this.ex.sky_tick(c.x, c.y, c.a ? 1 : 0, c.b ? 1 : 0);
  }

  /** Returns the 1-bit frame in U8g2 page layout (192 x 8 pages). */
  frame(): Uint8Array {
    const ptr = this.ex.sky_draw();
    return new Uint8Array(this.ex.memory.buffer, ptr, (SCREEN_W * SCREEN_H) / 8);
  }

  setMuted(m: boolean) {
    this.ex.sky_set_muted(m ? 1 : 0);
  }

  setGod(g: boolean) {
    this.ex.sky_set_god(g ? 1 : 0);
  }
}
