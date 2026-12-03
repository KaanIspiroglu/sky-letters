# Sky Letters

A handheld flight game on an ESP32 with a 192x64 monochrome LCD. You fly
historical air battles, collect real aircraft in a library, and after each
mission a letter from home arrives.

## Play it in the browser (React + WebAssembly)

The same C++ game is compiled to WebAssembly with plain clang (no Emscripten)
and runs inside a small React app that looks like the handheld: an LCD, an
analog stick and A/B buttons. It works with touch, mouse, or keyboard.

```sh
cd web
npm install
./build-wasm.sh      # after changing any C++ in src/ (writes public/skyletters.wasm)
npm run dev          # http://localhost:5173
```

The browser keeps the save in localStorage. The "Test panel" under the device
has the screen colour, mute, invincibility, and a save reset.

**Deploying:** every push to `main` publishes to GitHub Pages
(`.github/workflows/pages.yml`). `public/skyletters.wasm` is committed, so CI
only builds the React part and doesn't need clang. **Run `./build-wasm.sh` and
commit the .wasm whenever the C++ changes**, or the site will show the old
game. (Vercel/Netlify also work: set the root directory to `web`.)

## Run it on the PC with SDL2

```sh
cmake -S . -B build && cmake --build build -j
./build/skyletters
```

| Key | Action |
|---|---|
| Arrows / WASD | joystick |
| Z / J / Space | A: fire, select |
| X / K / Backspace | B: back |
| P | switch LCD colour (blue / yellow-green / white-on-black) |
| M | mute |
| Esc | quit |

A USB gamepad also works. Progress is saved to `skyletters.sav` in the folder
you run it from (`--save FILE` to change it, `--god` makes you invincible for
testing).

## How it plays

- **Hangar:** FLY, SHOP (buy the Spitfire, upgrade engine/guns/armor),
  LIBRARY, MAIL, REST.
- **Energy:** each mission costs 30, and REST gives it back (a new day).
- **Morale:** reading a new letter +15, winning +5, losing -10. At 70 or
  more you get an extra heart.
- **Takeoff:** pull UP when the speed is inside the VR window (best at 78 kt).
- **Battle:** stop the bombers before too many get past. Fighters hunt you.
- **Landing:** UP = less sink, DOWN = more. Follow the PAPI lights (2 filled +
  2 hollow = on the glide path; hollow = too low) and flare just before
  touchdown for a "BUTTER!" landing.

## Where to change things

| What | File |
|---|---|
| **Letters + title dedication** | `src/game/letters.cpp` |
| Aircraft (specs, stats, prices), missions | `src/game/data.cpp` |
| Pixel art (sprites are text, `#` = pixel) | `src/game/data.cpp` |
| ESP32 pins | `firmware/pins.h` |

## Layout

```
src/core/      canvas, font, input, platform interface (no hardware code)
src/game/      the game: scenes, content, sound
sim/           SDL2 desktop simulator
firmware/      ESP32 entry point (U8g2 + joystick + buzzer + flash save)
```

## ESP32 build

```sh
pip install platformio
pio run -t upload
```

Wiring is in `firmware/pins.h`. The LCD pins there are **placeholders** until
the module's pinout has been worked out.

### Finding the LCD pinout (HG1926414C, 20 pins, no labels)

You need a multimeter and a 10k potentiometer.

1. Pin 1 usually has a square pad.
2. With no power, use continuity mode to find GND (large copper areas or the
   frame) and VDD (the + side of the capacitors). They're probably pins 1 and 2.
3. Follow the backlight tabs back to the header (probably pins 19-20).
   In diode mode the backlight glows faintly.
4. Power only GND and +5V, then measure pins 15-20 against GND. The one that
   reads negative (-5 to -10 V) is VEE.
5. Wire the contrast pot: ends to VDD and VEE, wiper to V0 (pin 3). Turning
   it should show a block grid.
6. The rest are CS1, CS2, CS3 and RST. They're inputs, so swapping them is
   harmless. Find them with a test sketch.

### Notes

- The LCD is 5V and the ESP32 is 3.3V. Many KS0108 modules accept 3.3V
  logic; if yours shows garbage, add a 74HCT245 level shifter on the data
  and control lines.
- Power the joystick from **3.3V**.
