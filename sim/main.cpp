// SDL2 simulator: runs the exact same game code as the ESP32, on the desktop.
//
//   Arrows / WASD ... joystick         Z / J / Space ... A (fire, select)
//   X / K / Backspace ... B (back)     P ... LCD colour     M ... mute
//   Esc ... quit                       Gamepads work too (left stick, A, B).
//
// Headless test mode (no window): ./skyletters --script test.txt --out shots/
//   script lines: wait N | press KEY | hold KEY | release KEY | shot NAME
//   KEY: up down left right a b
#include <SDL.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../src/core/gfx.h"
#include "../src/core/input.h"
#include "../src/game/game.h"

using namespace sky;

// --------------------------------------------------------------- platform --

class SimPlatform : public Platform {
 public:
  std::string savePath = "skyletters.sav";
  bool headless = false;
  uint32_t fakeMs = 0;
  std::atomic<uint16_t> hz{0};

  uint32_t millis() override { return headless ? fakeMs : SDL_GetTicks(); }
  bool loadSave(void* data, size_t len) override {
    FILE* f = fopen(savePath.c_str(), "rb");
    if (!f) return false;
    size_t r = fread(data, 1, len, f);
    fclose(f);
    return r == len;
  }
  void writeSave(const void* data, size_t len) override {
    FILE* f = fopen(savePath.c_str(), "wb");
    if (!f) return;
    fwrite(data, 1, len, f);
    fclose(f);
  }
  void tone(uint16_t h) override { hz.store(h); }
};

// ------------------------------------------------------------------ audio --

struct Beeper {
  SimPlatform* pf;
  double phase = 0;
  int rate = 44100;
};

static void audioCallback(void* user, Uint8* stream, int len) {
  Beeper* b = (Beeper*)user;
  int16_t* out = (int16_t*)stream;
  int n = len / 2;
  uint16_t hz = b->pf->hz.load();
  for (int i = 0; i < n; i++) {
    if (hz == 0) {
      out[i] = 0;
      continue;
    }
    b->phase += (double)hz / b->rate;
    if (b->phase >= 1) b->phase -= 1;
    out[i] = b->phase < 0.5 ? 2500 : -2500;
  }
}

// -------------------------------------------------------------- rendering --

struct Palette {
  const char* name;
  uint32_t bg, off, on;  // background (grid gap), unlit pixel, lit pixel
};

static const Palette PALETTES[] = {
    {"blue", 0x1F3BC8, 0x2444D2, 0xEAF2FF},
    {"yellow-green", 0x97B23A, 0xA3BE42, 0x1C2A10},
    {"white-on-black", 0x000000, 0x0A0A0A, 0xF4F4F4},
};
static constexpr int NUM_PALETTES = sizeof(PALETTES) / sizeof(PALETTES[0]);

// Renders the canvas as an LCD: each pixel is a (scale-1) square with a gap.
static void renderLcd(const Canvas& c, const Palette& p, int scale, std::vector<uint32_t>& px) {
  int w = SCREEN_W * scale, h = SCREEN_H * scale;
  px.assign((size_t)w * h, p.bg);
  for (int y = 0; y < SCREEN_H; y++)
    for (int x = 0; x < SCREEN_W; x++) {
      uint32_t col = c.get(x, y) ? p.on : p.off;
      int gap = scale >= 3 ? 1 : 0;
      for (int j = 0; j < scale - gap; j++)
        for (int i = 0; i < scale - gap; i++) px[(size_t)(y * scale + j) * w + x * scale + i] = col;
    }
}

static bool writePpm(const std::string& path, const Canvas& c, const Palette& p, int scale) {
  std::vector<uint32_t> px;
  renderLcd(c, p, scale, px);
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) return false;
  int w = SCREEN_W * scale, h = SCREEN_H * scale;
  fprintf(f, "P6\n%d %d\n255\n", w, h);
  for (uint32_t v : px) {
    uint8_t rgb[3] = {(uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  return true;
}

// --------------------------------------------------------------- headless --

static int runScript(SimPlatform& pf, const std::string& script, const std::string& outDir, bool god) {
  std::ifstream in(script);
  if (!in) {
    fprintf(stderr, "cannot open script %s\n", script.c_str());
    return 1;
  }
  Game game(pf);
  InputTracker tracker;
  Canvas canvas;
  game.setMuted(true);
  game.debugGod = god;
  game.begin();

  std::map<std::string, bool> held;
  auto step = [&](const std::map<std::string, bool>& keys) {
    RawInput r;
    auto k = [&](const char* n) {
      auto it = keys.find(n);
      return it != keys.end() && it->second;
    };
    r.x = (k("right") ? 1.f : 0.f) - (k("left") ? 1.f : 0.f);
    r.y = (k("down") ? 1.f : 0.f) - (k("up") ? 1.f : 0.f);
    r.a = k("a");
    r.b = k("b");
    game.tick(tracker.update(r));
    game.draw(canvas);
    pf.fakeMs += 33;
  };

  std::string line;
  int lineNo = 0;
  while (std::getline(in, line)) {
    lineNo++;
    std::istringstream ss(line);
    std::string cmd, arg;
    ss >> cmd >> arg;
    if (cmd.empty() || cmd[0] == '#') continue;
    if (cmd == "wait") {
      int n = std::stoi(arg);
      for (int i = 0; i < n; i++) step(held);
    } else if (cmd == "press") {
      auto keys = held;
      keys[arg] = true;
      step(keys);
      step(held);
    } else if (cmd == "hold") {
      held[arg] = true;
    } else if (cmd == "release") {
      held[arg] = false;
    } else if (cmd == "shot") {
      std::string path = outDir + "/" + arg + ".ppm";
      if (!writePpm(path, canvas, PALETTES[0], 4)) fprintf(stderr, "cannot write %s\n", path.c_str());
    } else {
      fprintf(stderr, "%s:%d: unknown command '%s'\n", script.c_str(), lineNo, cmd.c_str());
      return 1;
    }
  }
  return 0;
}

// ------------------------------------------------------------ interactive --

int main(int argc, char** argv) {
  SimPlatform pf;
  std::string script, outDir = ".";
  int scale = 5;
  bool god = false;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "--script" && i + 1 < argc) script = argv[++i];
    else if (a == "--out" && i + 1 < argc) outDir = argv[++i];
    else if (a == "--save" && i + 1 < argc) pf.savePath = argv[++i];
    else if (a == "--scale" && i + 1 < argc) scale = std::stoi(argv[++i]);
    else if (a == "--god") god = true;
    else {
      fprintf(stderr, "usage: %s [--scale N] [--save FILE] [--god] [--script FILE --out DIR]\n", argv[0]);
      return 1;
    }
  }

  if (!script.empty()) {
    pf.headless = true;
    return runScript(pf, script, outDir, god);
  }

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
    fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
    return 1;
  }
  int winW = SCREEN_W * scale, winH = SCREEN_H * scale;
  SDL_Window* win = SDL_CreateWindow("Sky Letters (simulator)", SDL_WINDOWPOS_CENTERED,
                                     SDL_WINDOWPOS_CENTERED, winW, winH, 0);
  SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  SDL_Texture* tex =
      SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, winW, winH);

  Beeper beeper{&pf};
  SDL_AudioSpec want{}, have{};
  want.freq = 44100;
  want.format = AUDIO_S16SYS;
  want.channels = 1;
  want.samples = 512;
  want.callback = audioCallback;
  want.userdata = &beeper;
  SDL_AudioDeviceID audio = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
  if (audio) {
    beeper.rate = have.freq;
    SDL_PauseAudioDevice(audio, 0);
  }

  SDL_GameController* pad = nullptr;
  for (int i = 0; i < SDL_NumJoysticks() && !pad; i++)
    if (SDL_IsGameController(i)) pad = SDL_GameControllerOpen(i);

  Game game(pf);
  InputTracker tracker;
  Canvas canvas;
  game.debugGod = god;
  game.begin();

  int palette = 0;
  bool muted = false, running = true;
  std::vector<uint32_t> px;
  const double frameMs = 1000.0 / Game::FPS;
  double acc = 0;
  uint32_t last = SDL_GetTicks();

  while (running) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_QUIT) running = false;
      if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
        switch (ev.key.keysym.sym) {
          case SDLK_ESCAPE: running = false; break;
          case SDLK_p: palette = (palette + 1) % NUM_PALETTES; break;
          case SDLK_m:
            muted = !muted;
            game.setMuted(muted);
            break;
        }
      }
      if (ev.type == SDL_CONTROLLERDEVICEADDED && !pad) pad = SDL_GameControllerOpen(ev.cdevice.which);
    }

    uint32_t now = SDL_GetTicks();
    acc += now - last;
    last = now;
    if (acc > 200) acc = 200;  // don't spiral after a stall
    while (acc >= frameMs) {
      acc -= frameMs;
      const Uint8* k = SDL_GetKeyboardState(nullptr);
      RawInput r;
      r.x = (float)((k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) - (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]));
      r.y = (float)((k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]) - (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]));
      r.a = k[SDL_SCANCODE_Z] || k[SDL_SCANCODE_J] || k[SDL_SCANCODE_SPACE];
      r.b = k[SDL_SCANCODE_X] || k[SDL_SCANCODE_K] || k[SDL_SCANCODE_BACKSPACE];
      if (pad) {
        float ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f;
        float ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f;
        if (std::fabs(ax) > 0.2f) r.x = ax;
        if (std::fabs(ay) > 0.2f) r.y = ay;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) r.x = -1;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) r.x = 1;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP)) r.y = -1;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) r.y = 1;
        r.a = r.a || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A);
        r.b = r.b || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B);
      }
      game.tick(tracker.update(r));
    }

    game.draw(canvas);
    renderLcd(canvas, PALETTES[palette], scale, px);
    SDL_UpdateTexture(tex, nullptr, px.data(), winW * 4);
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, nullptr, nullptr);
    SDL_RenderPresent(ren);
  }

  if (audio) SDL_CloseAudioDevice(audio);
  if (pad) SDL_GameControllerClose(pad);
  SDL_DestroyTexture(tex);
  SDL_DestroyRenderer(ren);
  SDL_DestroyWindow(win);
  SDL_Quit();
  return 0;
}
