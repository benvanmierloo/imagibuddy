// Desktop simulator for the pet rig (openspec pet-parts-rig, design D12).
//
// Interactive (an SDL window, 320x240 at 3x):
//   bun run sim
//   mouse = the finger (move: the eyes follow; hold the button on the pet: mouth opens)
//   e / E  next / previous emotion        a  away (hide / show the pet)
//   p      picker round-trip (scribble the arena, re-copy the parts)
//   g      baby <-> grown-up (0.6 s tween) n  night sky on / off
//   f      eat      k  kick      d  daydream   i  next idle look / tic
//   b      burst (hearts / stars / sparkles)   y  speech bubble   c  banner   h  cycle care meters
//   s      next species (every species with a generated src/art/<sp>_parts.c)
//   q / Esc  quit
//
// Headless (no window): render N frames on a fake 33 ms clock, write a PNG.
//   bun run sim -- --shot out.png [--species NAME] [--emotion NAME] [--pointer X,Y] [--press]
//                 [--at HH:MM,YYYY-MM-DD]   (that moment in Belgium: sky colours, sun or moon shape, season; implies --scene)
//                 [--baby] [--away] [--night] [--blink 0|1|2] [--mouth 0|1]
//                 [--frames N] [--toggle-at F] [--scale S] [--aa 0|1]
//                 [--in-ram 0|1] [--picker-at F] [--swap-at F] [--bench]
//                 [--play eat|snack|drink|kick|dream [--dream N]] [--wish food|drink|play|clean|meds|plug|idea:NAME]
//                 [--dream daydream|idea:NAME|visitor:NAME]   (the morning dream, fresh-days-and-wardrobe D6: the thought
//                                                  bubble with that picture and the "z" dream mark, 5 s; daydream = --dream N's picture) [--idle POSE] [--trick flip|dance|wink|bow|peekaboo|wiggle|jump --trick-t MS] [--faces] [--picker-names]
//                 [--namepad [PREFILL] [--accents] [--rename] [--ask]]   (the naming keypad: empty, typed, or the accent pad;
//                                                  safer-choices: with the back arrow of a rename; OK pressed: the question)
//                 [--needs H,T,F,C] [--name N] [--age A] [--badge B]      (top bar, candy-redesign)
//                 [--rest feed|drink,STEP ...]   (a resting care button: greyed out, ring at STEP x 15 degrees; 24 = normal)
//                 [--picker-badges [all]]   (the picker with each tile's badge, every-animal-alive D9: food, moon, house, none; all = every kind)
//                 [--picker-battery MV [more]]   (the picker as the firmware lays it out, with its battery icon for a cell at MV millivolts, e.g. 3900 / 3655; 0 = no cell: no icon; more = with the "more" button, the widest row)
//                 [--animals-dot]   (the animals button's marker dot on the Grove's bar; implies --scene; combine with --page 5 for the away page)
//                 [--page N] [--not-now ID ...]   (the room bar, grove-and-rooms D3: 0 Bedroom 1 Bathroom 2 Grove 3 Kitchen
//                                                  (default) 4 Games corner 5 Grove away; a pale "not now" button by ui::Btn id)
//                 [--scene] [--room N] [--grove-days N] [--ball]   (the firmware's real scene: the biome, the room tiles + arrow
//                                                  tabs, the grove's unlocks for N good-care days, the kick ball; --room/--grove-days imply --scene)
//                 [--visitor butterfly|ladybug|snail|bird|hedgehog|frog]   (today's visitor in the Grove, fresh-days-and-wardrobe D7;
//                                                  implies --scene; --pointer X,Y --press on it plays its move)
//                 [--meet KIND --meet-t MS]   (the moment with the day's visitor, visitors-stay-and-play D3 D4: KIND as --visitor, which it
//                                                  implies (and --scene). The visitor wanders for 1 s, then the pet's grove visit and the
//                                                  visitor's moment on the front twin start together, as a tap on a free pet; the shot is MS
//                                                  after that tap (default 1500, the middle of the play window 750..2250; --frames is ignored))
//                 [--cover clear|few|overcast] [--rainbow] [--puddle puddle|pile] [--thought beanie|sunhat|snow]   (a forecast's sky, ground and thoughts, real-weather)
//                 [--weather rain|wind|snow]   (the day's weather in the Grove, fresh-days-and-wardrobe D7: drops and the
//                                                  puddle, blown leaves and the grass x2, flakes and the snow pile; implies
//                                                  --scene; --pointer X,Y --press on the puddle / pile ripples / puffs it)
//                 [--stars COUNT [--star-sparkle]]   (the Grove's six-star bar, grove-steady-care D6: COUNT gold stars from the left, 6 = full; the newest twinkles; use --page 2 or --room 2)
//                 [--date M-D] [--birthday M-D] [--child NAME] [--lang nl|en]   (seasons / special days / birthday)
//                 [--stage 1..4 [--gift BIT]]   (life stage size: baby kid teen grown; the worn gift: 1 bow 2 star 4 tiara 8 sweatband 16 nightcap 32 chef; default = the stage's own)
//                 [--piece NAME]   (the worn piece, fresh-days-and-wardrobe D2: none bow star tiara sweatband nightcap chef flowercrown partyhat
//                                   rainbowband goldcrown sunhat beanie bunnyears headphones feather cherryclip; without --stage: a grown-up)
//                 [--wardrobe [PAGE]] [--milestones N] [--ideas N] [--practice B,P,K,S]   (the wardrobe panel, fresh-days-and-wardrobe D8:
//                                   page 1.. (default 1), N milestones (0..4) and N ideas come true; the gifts follow --stage (default 4) / --gift
//                                   (--gift 32 = a foodie), --piece = the choice; --practice = a grown-up's counts toward the tiara (baths), sweatband
//                                   (plays), nightcap (books) and chef hat (snacks), D10: a count at its need 30/40/18/18 earns the accessory)
//                 [--width F]   (body width from weight, 0.85..1.25, 1.0 = as cut; combines with --baby / --stage)
//                 [--egg WARMTH [--egg-back]]   (the egg screen, hatch-and-grow: cracks at 33 / 66 / 90; with the back arrow, safer-choices)
//                 [--egg-ask]   (the picker's question before an egg, safer-choices)
//                 [--bath PCT[,X,Y]] [--burst-at X,Y]   (the sponge bath bar + sponge + bubbles; --burst-at puts the --burst particles at the finger)
//                 [--catch] [--memory [PAIRS]] [--memory-flip IDX] [--bedtime [lay]] [--sleep-blanket] [--game [TITLE]]   (play-and-games 4-5: blanket + lamp, the blanket over a sleeper, the game shell)
//                 [--burst heart|star|spark] [--say [TEXT]] [--banner TEXT [--banner TEXT ...]]   (fx, at frame 0)   (frame f is at (f+1)*33 ms)
//   bun run sim -- --list-emotions | --list-species
//   --species NAME also works interactively (default: panda).
// Exit status: 0 ok, 1 attach / PNG write failed, 2 bad arguments.
#include <lvgl.h>
#include <SDL2/SDL.h>
#include <zlib.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <vector>

#include "app.h"

// The firmware's lv_conf.h routes LVGL asserts here (main.cpp on the board).
extern "C" void lvAssertHook(void) {
  fprintf(stderr, "[lv-assert] LVGL assertion failed\n");
  abort();
}

static const int W = 320, H = 240;
// --piece names, indexed by life::Piece value (append-only, as the enum).
static const char* const PIECE_NAMES[life::PIECE_COUNT + 1] = {
  "none", "bow", "star", "tiara", "sweatband", "nightcap", "chef", "flowercrown", "partyhat", "rainbowband",
  "goldcrown", "sunhat", "beanie", "bunnyears", "headphones", "feather", "cherryclip"};

// ---- headless display ------------------------------------------------------------
static uint32_t s_fakeMs = 0;
static uint32_t fakeTick() { return s_fakeMs; }
static uint16_t s_fb[W * H];
static void flushNop(lv_display_t* d, const lv_area_t*, uint8_t*) { lv_display_flush_ready(d); }

// ---- minimal PNG writer (zlib) ---------------------------------------------------
static void be32(std::vector<uint8_t>& v, uint32_t x) {
  for (int i = 3; i >= 0; i--) v.push_back((x >> (i * 8)) & 0xFF);
}
static void chunk(FILE* f, const char* type, const std::vector<uint8_t>& data) {
  std::vector<uint8_t> v;
  be32(v, (uint32_t)data.size());
  v.insert(v.end(), type, type + 4);
  v.insert(v.end(), data.begin(), data.end());
  uLong crc = crc32(0, v.data() + 4, (uInt)(v.size() - 4));
  be32(v, (uint32_t)crc);
  fwrite(v.data(), 1, v.size(), f);
}
static void mkdirs(const char* path) {   // parent directories of `path`
  std::vector<char> p(path, path + strlen(path) + 1);
  for (size_t i = 1; i < p.size(); i++) {
    if (p[i] != '/') continue;
    p[i] = 0;
    mkdir(p.data(), 0755);
    p[i] = '/';
  }
}
static bool writePng(const char* path, const uint16_t* fb, int scale) {
  const int ow = W * scale, oh = H * scale;
  std::vector<uint8_t> raw;
  raw.reserve((size_t)(ow * 3 + 1) * oh);
  for (int y = 0; y < oh; y++) {
    raw.push_back(0);
    for (int x = 0; x < ow; x++) {
      const uint16_t c = fb[(y / scale) * W + x / scale];
      const uint8_t r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
      raw.push_back((r << 3) | (r >> 2));
      raw.push_back((g << 2) | (g >> 4));
      raw.push_back((b << 3) | (b >> 2));
    }
  }
  uLongf zlen = compressBound((uLong)raw.size());
  std::vector<uint8_t> z(zlen);
  if (compress2(z.data(), &zlen, raw.data(), (uLong)raw.size(), 6) != Z_OK) return false;
  z.resize(zlen);
  mkdirs(path);
  FILE* f = fopen(path, "wb");
  if (!f) return false;
  static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  fwrite(sig, 1, 8, f);
  std::vector<uint8_t> ihdr;
  be32(ihdr, ow);
  be32(ihdr, oh);
  ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});   // 8-bit RGB
  chunk(f, "IHDR", ihdr);
  chunk(f, "IDAT", z);
  chunk(f, "IEND", {});
  return fclose(f) == 0;
}

// ---- interactive keys -------------------------------------------------------------
// An SDL event watch sees every event without consuming it (LVGL's SDL driver
// still gets the mouse); keys are queued here and handled in the main loop.
static std::vector<SDL_Keycode> s_keys;
static int keyWatch(void*, SDL_Event* e) {
  if (e->type == SDL_KEYDOWN && !e->key.repeat) {
    SDL_Keycode k = e->key.keysym.sym;
    if ((e->key.keysym.mod & KMOD_SHIFT) && k >= 'a' && k <= 'z') k = k - 'a' + 'A';
    s_keys.push_back(k);
  }
  return 1;
}
static bool handleKey(SDL_Keycode k, uint32_t now) {
  switch (k) {
    case 'e': app::setEmotion(app::emotion() + 1); break;
    case 'E': app::setEmotion(app::emotion() - 1); break;
    case 'a': app::setAway(!app::away()); break;
    case 'g': app::setBaby(!app::baby(), now, false); break;
    case 'n': app::setNight(!app::night()); break;
    case 'b': { static int k = 0; app::fxBurst(k++, 4); break; }      // hearts / stars / sparkles
    case 'y': app::fxSay("Honger"); break;                            // picture bubble
    case 'c': app::fxBanner("Fijne verjaardag, Annelotte!"); break;   // banner (press again: it queues)
    case 'h': {                                                       // cycle the care meters
      static int step = 0;
      static const int V[4][4] = {{100, 75, 50, 25}, {80, 60, 40, 0}, {10, 10, 10, 10}, {100, 100, 100, 100}};
      step = (step + 1) % 4;
      app::setNeeds(V[step][0], V[step][1], V[step][2], V[step][3]);
      break;
    }
    case 'p': app::pickerRoundTrip(); break;
    case 's': app::nextSpecies(); break;
    case 'f': app::playEat(now); break;
    case 'k': app::playKick(now); break;
    case 'd': { static int n = 0; app::playDaydream(now, n++); break; }   // the next daydream picture
    case 'i': {   // cycle the idle looks / tics
      static const char* IDLE[] = {"happy2", "happy3", "ears_up", "tail_left", "blink", "happy"};
      static int n = 0;
      app::playIdle(IDLE[n++ % 6]);
      break;
    }
    case 'q': case SDLK_ESCAPE: return false;
    default: break;
  }
  return true;
}

// Shot mode has no mouse: a scripted pointer so --press really goes through LVGL's
// hit-testing (the action bar's touch containers) and fires the real handlers.
static lv_point_t s_fakePt = {0, 0};
static bool s_fakeDown = false;
static void fakePointerRead(lv_indev_t*, lv_indev_data_t* d) {
  d->point = s_fakePt;
  d->state = s_fakeDown ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static int usage(const char* bad) {
  fprintf(stderr, "pet_sim: bad argument '%s' (see the header of tools/sim/main.cpp,\n"
                  "or docs/development-guide.md \"Desktop simulator\")\n", bad);
  return 2;
}

int main(int argc, char** argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const char* shot = nullptr;
  bool inRam = true, baby = false, bench = false, away = false, night = false, press = false, faces = false;
  int frames = 60, scale = 3, zoom = 3, toggleAt = -1, pickerAt = -1, swapAt = -1, emotion = 0;
  int ptrX = -1, ptrY = -1, latch = -1;
  const char* play = nullptr;
  const char* idle = nullptr;
  int trick = -1;
  int dreamIdx = 0, wish = -1;                       // --dream N (Species::dreams index), --wish (a Wish)
  bool plug = false;                                 // --wish plug: the battery's plug in the same bubble
  int idea = -1;                                     // --wish idea:NAME: today's idea (a today::Idea) with its mark
  int morning = -1, morningWhat = 0;                 // --dream daydream|idea:NAME|visitor:NAME: the morning dream (1 + DreamKind - 1)
  int visitor = -1;                                  // --visitor NAME: today's visitor (a today::Scene) in the Grove
  int meet = -1, meetT = -1;                         // --meet NAME [--meet-t MS]: the moment with it, MS after the tap (default 1500)
  int cover = -1;                                    // --cover clear|few|overcast (a ui::Cover)
  bool rainbow = false;
  int thought = 0;                                   // --thought beanie|sunhat|snow (a forecast::Thought)
  grove_view::Wet lying = grove_view::Wet::None;     // --puddle puddle|pile
  int weather = -1;                                  // --weather rain|wind|snow: the day's weather (a today::Weather)
  const char *hudName = nullptr, *hudAge = nullptr, *hudBadge = nullptr, *sayText = nullptr, *banners[5];
  int eggWarmth = -1, stage = 0, giftBit = -1, piece = -1;
  int wardrobePage = -1, milestones = 0, ideas = 0;   // --wardrobe [PAGE] (0-based here), --milestones, --ideas
  int practice[4] = {0, 0, 0, 0};                     // --practice B,P,K,S: baths, plays, books, snacks (grown-up care counts)
  float bodyWidth = 0.f;
  int bathPct = -1, bathX = 160, bathY = 120, burstAtX = -1, burstAtY = -1;
  int bedtime = 0;                                  // 1 = bedtime open, 2 = the blanket already laid
  bool sleepBlanket = false;
  int barPage = -1, nNotNow = 0, notNow[3];
  bool scene = false, groveBall = false;
  int room = -1, groveDays = 0;
  int starCount = -1;                    // --stars
  bool starSparkle = false;              // --star-sparkle
  const char* game = nullptr;
  bool catchGame = false;
  int memoryGame = 0, memSolve = 0, memFlip = -1;   // memoryGame 1 = open
  int nBanners = 0, burstKind = -1, nh[4] = {-1, 0, 0, 0};
  int nRests = 0, restId[3], restStep[3];   // --rest BTN,STEP (repeatable)
  bool say = false, langEn = false, pickerNames = false, namepad = false, accents = false;
  bool rename = false, ask = false, eggBack = false, eggAsk = false;   // safer-choices
  int pickerBadges = 0;                  // 1 = --picker-badges, 2 = --picker-badges all
  int pickerBattMv = -1;                 // --picker-battery MV (-1 = off)
  bool pickerBattMore = false;           // ... [more]
  bool animalsDot = false;               // --animals-dot
  const char* namepadText = "";
  int atH = 0, atMi = 0, atY = 0, atMo = 0, atD = 0;
  int dateM = 0, dateD = 0, bdayM = 0, bdayD = 0;
  const char* childName = nullptr;
  RigInput ovr;
  for (int i = 1; i < argc; i++) {
    const char* a = argv[i];
    auto next = [&]() -> const char* { return i + 1 < argc ? argv[++i] : nullptr; };
    const char* v = nullptr;
    if (!strcmp(a, "--shot")) { if (!(shot = next())) return usage(a); }
    else if (!strcmp(a, "--frames")) { if (!(v = next()) || (frames = atoi(v)) < 1) return usage(a); }
    else if (!strcmp(a, "--pointer")) { if (!(v = next()) || sscanf(v, "%d,%d", &ptrX, &ptrY) != 2) return usage(a); }
    else if (!strcmp(a, "--press")) press = true;
    else if (!strcmp(a, "--latch")) { if (!(v = next())) return usage(a); latch = atoi(v); }
    else if (!strcmp(a, "--emotion")) {
      if (!(v = next()) || (emotion = app::emotionByName(v)) < 0) {
        fprintf(stderr, "pet_sim: unknown emotion '%s'; one of:", v ? v : "");
        for (int e = 0; e < app::emotionCount(); e++) fprintf(stderr, " %s", app::emotionName(e));
        fprintf(stderr, "\n");
        return 2;
      }
    }
    else if (!strcmp(a, "--species")) {
      if (!(v = next()) || !app::selectSpecies(v)) {
        fprintf(stderr, "pet_sim: unknown species '%s'; one of:", v ? v : "");
        for (int s = 0; s < app::speciesCount(); s++) fprintf(stderr, " %s", app::speciesName(s));
        fprintf(stderr, "\n");
        return 2;
      }
    }
    else if (!strcmp(a, "--list-species")) {
      for (int s = 0; s < app::speciesCount(); s++) printf("%s\n", app::speciesName(s));
      return 0;
    }
    else if (!strcmp(a, "--list-emotions")) {
      for (int e = 0; e < app::emotionCount(); e++) printf("%s\n", app::emotionName(e));
      return 0;
    }
    else if (!strcmp(a, "--baby")) baby = true;
    else if (!strcmp(a, "--stage")) { if (!(v = next()) || (stage = atoi(v)) < 1 || stage > 4) return usage(a); }
    else if (!strcmp(a, "--gift")) { if (!(v = next()) || (giftBit = atoi(v)) < 0) return usage(a); }
    else if (!strcmp(a, "--piece")) {
      if (!(v = next())) return usage(a);
      piece = -1;
      for (int i = 0; i <= life::PIECE_COUNT; i++)
        if (!strcmp(v, PIECE_NAMES[i])) piece = i;
      if (piece < 0) {
        fprintf(stderr, "unknown piece '%s'; one of:", v);
        for (int i = 0; i <= life::PIECE_COUNT; i++) fprintf(stderr, " %s", PIECE_NAMES[i]);
        fprintf(stderr, "\n");
        return 2;
      }
    }
    else if (!strcmp(a, "--wardrobe")) {
      wardrobePage = 0;
      if (i + 1 < argc && strncmp(argv[i + 1], "--", 2)) { wardrobePage = atoi(argv[++i]) - 1; if (wardrobePage < 0) return usage(a); }
    }
    else if (!strcmp(a, "--milestones")) { if (!(v = next()) || (milestones = atoi(v)) < 0 || milestones > 4) return usage(a); }
    else if (!strcmp(a, "--ideas")) { if (!(v = next()) || (ideas = atoi(v)) < 0) return usage(a); }
    else if (!strcmp(a, "--practice")) {
      if (!(v = next()) || sscanf(v, "%d,%d,%d,%d", &practice[0], &practice[1], &practice[2], &practice[3]) != 4) return usage(a);
    }
    else if (!strcmp(a, "--width")) { if (!(v = next()) || (bodyWidth = (float)atof(v)) <= 0.f) return usage(a); }
    else if (!strcmp(a, "--away")) away = true;
    else if (!strcmp(a, "--night")) night = true;
    else if (!strcmp(a, "--at")) {   // a moment in Belgium: its sky colours, the sun or the moon's real shape, and the season
      if (!(v = next()) || sscanf(v, "%d:%d,%d-%d-%d", &atH, &atMi, &atY, &atMo, &atD) != 5) return usage(a);
      scene = true;
    }
    else if (!strcmp(a, "--blink")) { if (!(v = next())) return usage(a); ovr.force_blink = (int8_t)atoi(v); }
    else if (!strcmp(a, "--mouth")) { if (!(v = next())) return usage(a); ovr.force_mouth = (int8_t)atoi(v); }
    else if (!strcmp(a, "--swap-at")) { if (!(v = next())) return usage(a); swapAt = atoi(v); }
    else if (!strcmp(a, "--picker-at")) { if (!(v = next())) return usage(a); pickerAt = atoi(v); }
    else if (!strcmp(a, "--toggle-at")) { if (!(v = next())) return usage(a); toggleAt = atoi(v); }
    else if (!strcmp(a, "--scale")) { if (!(v = next()) || (scale = atoi(v)) < 1) return usage(a); }
    else if (!strcmp(a, "--zoom")) { if (!(v = next()) || (zoom = atoi(v)) < 1) return usage(a); }
    else if (!strcmp(a, "--aa")) { if (!(v = next())) return usage(a); PetRig::antialias = atoi(v) != 0; }
    else if (!strcmp(a, "--in-ram")) { if (!(v = next())) return usage(a); inRam = atoi(v) != 0; }
    else if (!strcmp(a, "--bench")) bench = true;
    else if (!strcmp(a, "--play")) {   // eat | snack | drink | kick | dream, starting at frame 0
      if (!(play = next()) || (strcmp(play, "eat") && strcmp(play, "snack") && strcmp(play, "drink") &&
                               strcmp(play, "kick") && strcmp(play, "dream")))
        return usage(play ? play : a);
    }
    else if (!strcmp(a, "--dream")) {   // N: the daydream index for --play dream; else the morning dream (fresh-days-and-wardrobe D6)
      if (!(v = next())) return usage(a);
      if (v[0] >= '0' && v[0] <= '9') { if ((dreamIdx = atoi(v)) < 0) return usage(a); }
      else if (!strcmp(v, "daydream")) morning = 0;
      else if (!strncmp(v, "idea:", 5)) {
        for (int i = 1; i <= today::IDEA_MAX; i++) if (!strcmp(v + 5, today::ideaName((uint8_t)i))) { morning = 1; morningWhat = i; }
        if (morning != 1) return usage(a);
      }
      else if (!strncmp(v, "visitor:", 8)) {
        for (int k = 1; k <= today::VISITOR_COUNT; k++) if (!strcmp(v + 8, today::sceneName((uint8_t)k))) { morning = 2; morningWhat = k; }
        if (morning != 2) return usage(a);
      }
      else return usage(a);
    }
    else if (!strcmp(a, "--wish")) {   // the thought bubble's wish picture (books-tricks-wishes 4.4), starting at frame 0
      if (!(v = next())) return usage(a);
      static const char* const WISHES[] = {"food", "drink", "play", "clean", "meds"};   // Wish::Food..Medicine
      wish = -1;
      for (int w = 0; w < 5; w++) if (!strcmp(v, WISHES[w])) wish = w + 1;
      if (!strcmp(v, "plug")) plug = true;   // not a Wish: the battery's own thought
      else if (!strncmp(v, "idea:", 5)) {    // today's idea (fresh-days-and-wardrobe D5): idea:pond .. idea:cuddle
        for (int i = 1; i <= today::IDEA_MAX; i++) if (!strcmp(v + 5, today::ideaName((uint8_t)i))) idea = i;
        if (idea < 0) return usage(a);
      }
      else if (wish < 0) return usage(a);
    }
    else if (!strcmp(a, "--needs")) { if (!(v = next()) || sscanf(v, "%d,%d,%d,%d", &nh[0], &nh[1], &nh[2], &nh[3]) != 4) return usage(a); }
    else if (!strcmp(a, "--rest")) {   // a resting care button (need-pacing D5): feed|drink,STEP (0..24)
      char btn[8];
      if (nRests >= 3 || !(v = next()) || sscanf(v, "%7[a-z],%d", btn, &restStep[nRests]) != 2 ||
          restStep[nRests] < 0 || restStep[nRests] > 24) return usage(a);
      restId[nRests] = !strcmp(btn, "feed") ? 0 : !strcmp(btn, "drink") ? 1 : -1;   // SIM_ACTIONS ids
      if (restId[nRests] < 0) return usage(a);
      nRests++;
    }
    else if (!strcmp(a, "--name")) { if (!(hudName = next())) return usage(a); }
    else if (!strcmp(a, "--age")) { if (!(hudAge = next())) return usage(a); }
    else if (!strcmp(a, "--badge")) { if (!(hudBadge = next())) return usage(a); }
    else if (!strcmp(a, "--burst")) {
      if (!(v = next())) return usage(a);
      burstKind = !strcmp(v, "heart") ? 0 : !strcmp(v, "star") ? 1 : !strcmp(v, "spark") ? 2 : -1;
      if (burstKind < 0) return usage(v);
    }
    else if (!strcmp(a, "--bath")) { if (!(v = next()) || sscanf(v, "%d,%d,%d", &bathPct, &bathX, &bathY) < 1) return usage(a); }
    else if (!strcmp(a, "--bedtime")) { bedtime = 1; if (i + 1 < argc && !strcmp(argv[i + 1], "lay")) { bedtime = 2; i++; } }
    else if (!strcmp(a, "--sleep-blanket")) sleepBlanket = true;
    else if (!strcmp(a, "--scene")) scene = true;
    else if (!strcmp(a, "--room")) { if (!(v = next()) || (room = atoi(v)) < 0 || room > 4) return usage(a); scene = true; }
    else if (!strcmp(a, "--grove-days")) { if (!(v = next()) || (groveDays = atoi(v)) < 0) return usage(a); scene = true; }
    else if (!strcmp(a, "--ball")) { groveBall = true; scene = true; }
    else if (!strcmp(a, "--visitor")) {   // today's visitor in the Grove (fresh-days-and-wardrobe D7)
      if (!(v = next())) return usage(a);
      for (int k = 1; k <= today::VISITOR_COUNT; k++) if (!strcmp(v, today::sceneName((uint8_t)k))) visitor = k;
      if (visitor < 0) return usage(a);
      scene = true;
    }
    else if (!strcmp(a, "--meet")) {   // the moment with the day's visitor (visitors-stay-and-play D6): implies --visitor and --scene
      if (!(v = next())) return usage(a);
      for (int k = 1; k <= today::VISITOR_COUNT; k++) if (!strcmp(v, today::sceneName((uint8_t)k))) meet = k;
      if (meet < 0) return usage(a);
      visitor = meet;
      scene = true;
    }
    else if (!strcmp(a, "--meet-t")) { if (!(v = next()) || (meetT = atoi(v)) < 0) return usage(a); }
    else if (!strcmp(a, "--cover")) {     // a forecast's sky (real-weather D8)
      if (!(v = next())) return usage(a);
      scene = true;
      cover = !strcmp(v, "clear") ? 0 : !strcmp(v, "few") ? 1 : !strcmp(v, "overcast") ? 2 : -1;
      if (cover < 0) return usage(a);
    }
    else if (!strcmp(a, "--thought")) {   // a weather thought (real-weather D11)
      if (!(v = next())) return usage(a);
      thought = !strcmp(v, "beanie") ? 1 : !strcmp(v, "sunhat") ? 2 : !strcmp(v, "snow") ? 3 : 0;
      if (!thought) return usage(a);
    }
    else if (!strcmp(a, "--rainbow")) { rainbow = true; scene = true; }
    else if (!strcmp(a, "--puddle")) {
      if (!(v = next())) return usage(a);
      scene = true;
      lying = !strcmp(v, "puddle") ? grove_view::Wet::Puddle : !strcmp(v, "pile") ? grove_view::Wet::Pile : grove_view::Wet::None;
      if (lying == grove_view::Wet::None) return usage(a);
    }
    else if (!strcmp(a, "--weather")) {   // the day's weather in the Grove (fresh-days-and-wardrobe D7)
      if (!(v = next())) return usage(a);
      for (int k = 1; k <= (int)today::Weather::Wind; k++) if (!strcmp(v, today::weatherName((today::Weather)k))) weather = k;
      if (weather < 0) return usage(a);
      scene = true;
    }
    else if (!strcmp(a, "--stars")) { if (!(v = next()) || (starCount = atoi(v)) < 0) return usage(a); }
    else if (!strcmp(a, "--star-sparkle")) starSparkle = true;
    else if (!strcmp(a, "--page")) { if (!(v = next()) || (barPage = atoi(v)) < 0 || barPage > 5) return usage(a); }
    else if (!strcmp(a, "--not-now")) { if (nNotNow >= 3 || !(v = next())) return usage(a); notNow[nNotNow++] = atoi(v); }
    else if (!strcmp(a, "--catch")) catchGame = true;
    else if (!strcmp(a, "--memory")) { memoryGame = 1; if (i + 1 < argc && strncmp(argv[i + 1], "--", 2)) memSolve = atoi(argv[++i]); }
    else if (!strcmp(a, "--memory-flip")) { if (!(v = next())) return usage(a); memFlip = atoi(v); memoryGame = 1; }
    else if (!strcmp(a, "--game")) { game = ""; if (i + 1 < argc && strncmp(argv[i + 1], "--", 2)) game = argv[++i]; }
    else if (!strcmp(a, "--burst-at")) { if (!(v = next()) || sscanf(v, "%d,%d", &burstAtX, &burstAtY) != 2) return usage(a); }
    else if (!strcmp(a, "--say")) { say = true; if (i + 1 < argc && strncmp(argv[i + 1], "--", 2)) sayText = argv[++i]; }
    else if (!strcmp(a, "--banner")) { if (nBanners >= 5 || !(banners[nBanners] = next())) return usage(a); nBanners++; }
    else if (!strcmp(a, "--date")) { if (!(v = next()) || sscanf(v, "%d-%d", &dateM, &dateD) != 2) return usage(a); }
    else if (!strcmp(a, "--birthday")) { if (!(v = next()) || sscanf(v, "%d-%d", &bdayM, &bdayD) != 2) return usage(a); }
    else if (!strcmp(a, "--child")) { if (!(childName = next())) return usage(a); }
    else if (!strcmp(a, "--lang")) { if (!(v = next())) return usage(a); langEn = !strcmp(v, "en"); }
    else if (!strcmp(a, "--trick")) {   // flip|dance|wink|bow|peekaboo|wiggle|jump (play::Trick order)
      if (!(v = next())) return usage(a);
      static const char* const TRICK_NAMES[] = {"flip", "dance", "wink", "bow", "peekaboo", "wiggle", "jump"};
      trick = -1;
      for (int t = 0; t < (int)(sizeof(TRICK_NAMES) / sizeof(TRICK_NAMES[0])); t++) if (!strcmp(v, TRICK_NAMES[t])) trick = t;
      if (trick < 0) return usage(a);
    }
    else if (!strcmp(a, "--trick-t")) { if (!(v = next())) return usage(a); frames = atoi(v) / 33 + 1; }
    else if (!strcmp(a, "--idle")) { if (!(idle = next())) return usage(a); }
    else if (!strcmp(a, "--egg")) { if (!(v = next()) || (eggWarmth = atoi(v)) < 0) return usage(a); }
    else if (!strcmp(a, "--faces")) faces = true;
    else if (!strcmp(a, "--picker-names")) pickerNames = true;
    else if (!strcmp(a, "--picker-badges")) { pickerBadges = 1; if (i + 1 < argc && !strcmp(argv[i + 1], "all")) { pickerBadges = 2; i++; } }
    else if (!strcmp(a, "--picker-battery")) { if (!(v = next()) || (pickerBattMv = atoi(v)) < 0) return usage(a); if (i + 1 < argc && !strcmp(argv[i + 1], "more")) { pickerBattMore = true; i++; } }
    else if (!strcmp(a, "--animals-dot")) { animalsDot = true; scene = true; }
    else if (!strcmp(a, "--namepad")) { namepad = true; if (i + 1 < argc && strncmp(argv[i + 1], "--", 2)) namepadText = argv[++i]; }
    else if (!strcmp(a, "--rename")) rename = true;
    else if (!strcmp(a, "--ask")) ask = true;
    else if (!strcmp(a, "--egg-back")) eggBack = true;
    else if (!strcmp(a, "--egg-ask")) eggAsk = true;
    else if (!strcmp(a, "--accents")) accents = true;   // the picker's tile grid over the scene
    else return usage(a);
  }

  if (meetT >= 0 && meet < 0) return usage("--meet-t (needs --meet KIND)");
  if (meet > 0 && !shot) return usage("--meet (headless only: needs --shot)");
  if (meetT < 0) meetT = 1500;                         // the middle of the play window (750..2250 ms)

  lv_init();
  lv_display_t* disp;
  lv_indev_t* mouse = nullptr;
  if (shot) {
    lv_tick_set_cb(fakeTick);
    disp = lv_display_create(W, H);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp, s_fb, nullptr, sizeof(s_fb), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(disp, flushNop);
    lv_indev_t* fake = lv_indev_create();
    lv_indev_set_type(fake, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(fake, fakePointerRead);
  } else {
    disp = lv_sdl_window_create(W, H);
    lv_sdl_window_set_zoom(disp, (float)zoom);
    lv_sdl_window_set_title(disp, "imagibuddy sim  (mouse = finger, e/E emotion, s species, a away, g baby, f/k/d eat/kick/dream, i idle, q quit)");
    mouse = lv_sdl_mouse_create();
    SDL_AddEventWatch(keyWatch, nullptr);
  }

  if (scene) app::useScene(groveDays);
  if (!app::begin(inRam)) return 1;
  if (emotion) app::setEmotion(emotion);
  if (baby) app::setBaby(true, 0, true);
  if (bodyWidth > 0.f) app::setBodyWidth(bodyWidth);
  if ((piece >= 0 || wardrobePage >= 0) && !stage) stage = 4;   // --piece / --wardrobe alone: a grown-up
  if (stage)
    app::setStage(stage, piece >= 0     ? (life::Piece)piece
                         : giftBit >= 0 ? life::giftPiece((uint8_t)giftBit)
                         : stage == 2   ? life::Piece::Bow
                         : stage == 3   ? life::Piece::Star
                         : stage == 4   ? life::Piece::Tiara
                                        : life::Piece::None);
  if (away) app::setAway(true);
  if (night) app::setNight(true);
  if (atY && !app::setAt(atY, atMo, atD, atH, atMi)) return usage("--at");
  if (atY && !dateM) { dateM = atMo; dateD = atD; }
  if (latch >= 0) app::setLatched(latch, true);
  if (press && ptrX >= 0) { s_fakePt.x = ptrX; s_fakePt.y = ptrY; }   // goes down at frame 5, once layout exists
  if (play) {
    if (!strcmp(play, "eat")) app::playEat(0);
    else if (!strcmp(play, "snack")) app::playEat(0, 1);
    else if (!strcmp(play, "drink")) app::playEat(0, 2);
    else if (!strcmp(play, "kick")) app::playKick(0);
    else app::playDaydream(0, dreamIdx);
  }
  if (wish > 0) app::playWish(0, (Wish)wish);
  if (plug) app::playPlug(0);
  if (idea > 0) app::playIdea(0, (today::Idea)idea);
  if (thought > 0) app::playWeather(0, (forecast::Thought)thought);
  if (morning >= 0) app::playMorningDream(0, (today::DreamKind)morning, (uint8_t)morningWhat, dreamIdx);
  if (idle) app::playIdle(idle);
  if (trick >= 0) app::playTrick(trick, s_fakeMs);
  if (faces) app::showFaces();
  if (pickerNames) app::showPickerNames();
  if (pickerBadges) app::showPickerBadges(pickerBadges == 2);
  if (pickerBattMv >= 0) app::showPickerBattery(pickerBattMv, pickerBattMore);
  if (animalsDot) app::setMarker(true);
  if (langEn) app::setLanguageEn(true);   // the keypad and the question write their texts once, when they open
  if (namepad) app::showNamepad(namepadText, accents, rename, ask);
  if (eggAsk) app::showEggAsk();
  if (eggWarmth >= 0) app::showEgg(eggWarmth, eggBack);
  if (nh[0] >= 0) app::setNeeds(nh[0], nh[1], nh[2], nh[3]);
  for (int r = 0; r < nRests; r++) app::setRest(restId[r], restStep[r]);
  if (room >= 0) app::setRoom(room);
  if (groveBall) app::showGroveBall(true);
  if (visitor > 0) app::showVisitor((today::Scene)visitor);
  if (weather > 0) app::showWeather((today::Weather)weather);
  if (cover >= 0 || rainbow || lying != grove_view::Wet::None) app::showSky(cover < 0 ? ui::Cover::Few : (ui::Cover)cover, rainbow, lying);
  if (barPage >= 0) app::setBarPage(barPage);
  if (starCount >= 0 || starSparkle) app::setStars(starCount < 0 ? 0 : starCount, starSparkle, s_fakeMs);
  for (int k = 0; k < nNotNow; k++) app::setNotNow(notNow[k]);
  app::setHudText(hudName, hudAge, hudBadge);
  if (burstKind >= 0) { if (burstAtX >= 0) app::fxBurstAt(burstKind, 3, burstAtX, burstAtY); else app::fxBurst(burstKind, 4); }
  if (bathPct >= 0) app::showBath(bathPct, bathX, bathY, 0);
  if (bedtime) app::showBedtime(bedtime == 2);
  if (sleepBlanket) app::showSleepBlanket();
  if (catchGame) app::startCatch(s_fakeMs);
  if (memoryGame) app::startMemory(s_fakeMs, memSolve, memFlip);
  if (game) app::showGame(*game ? game : "Catch");
  if (say) app::fxSay(sayText);
  app::setLanguageEn(langEn);
  if (wardrobePage >= 0) {   // after the stage and the language: the gifts that stage has had, the style gift from --gift (default the tiara)
    const uint8_t style = giftBit >= life::GIFT_TIARA ? (uint8_t)giftBit : (uint8_t)life::GIFT_TIARA;
    const uint8_t gifts = stage >= 4 ? (uint8_t)(life::GIFT_BOW | life::GIFT_STAR | style) : stage == 3 ? (uint8_t)(life::GIFT_BOW | life::GIFT_STAR)
                        : stage == 2 ? (uint8_t)life::GIFT_BOW : (uint8_t)0;
    app::showWardrobe(gifts, stage, practice, milestones, ideas, wardrobePage, piece);
  }
  if (bdayM) app::setBirthday(bdayM, bdayD, childName);
  if (dateM) app::setDate(dateM, dateD);   // after the birthday: decorFor reads it
  for (int b = 0; b < nBanners; b++) app::fxBanner(banners[b]);

  if (shot) {
    double renderNs = 0;
    // --meet: the visitor wanders for WARM frames (it is placed, and the pet's rig has settled), then the tap lands on a
    // frame boundary and the shot is its last frame, exactly meetT ms after it (the fake clock steps 33 ms a frame).
    const int WARM = 30;
    uint32_t meetAt = 0;
    if (meet > 0) {
      frames = WARM + (meetT > 0 ? (meetT + 32) / 33 : 1);
      meetAt = (uint32_t)frames * 33 - (uint32_t)meetT;
    }
    for (int f = 0; f < frames; f++) {
      s_fakeMs += 33;
      if (meet > 0 && f == WARM && !app::startMeet((today::Scene)meet, meetAt)) return 1;
      if (f == 5 && press && ptrX >= 0) s_fakeDown = true;   // after the first layout pass, or the press misses
      if (f == 10 && (wardrobePage >= 0 || namepad || eggAsk)) s_fakeDown = false;   // these act on lift (safer-choices)
      if (f == toggleAt) app::setBaby(!app::baby(), s_fakeMs, false);
      if (f == pickerAt) app::pickerRoundTrip();
      if (f == swapAt) app::swapRoundTrip();
      RigInput in = ovr;
      in.now_ms = s_fakeMs;
      in.pointer = ptrX >= 0;
      in.pressed = press && ptrX >= 0;
      in.px = ptrX;
      in.py = ptrY;
      app::tick(in);
      // --bench: redraw the pet's box every frame (worst case: it all moved)
      if (bench) { lv_area_t ar = {60, 20, 260, 239}; lv_obj_invalidate_area(lv_screen_active(), &ar); }
      const uint64_t t0 = SDL_GetPerformanceCounter();
      lv_timer_handler();
      renderNs += (SDL_GetPerformanceCounter() - t0) * 1e9 / SDL_GetPerformanceFrequency();
    }
    if (bench) printf("bench: %.3f ms/frame (Mac; only ratios mean anything for the ESP32)\n",
                      renderNs / 1e6 / frames);
    lv_refr_now(nullptr);
    if (meet > 0) app::meetReport(today::sceneName((uint8_t)meet), meetT);
    if (!writePng(shot, s_fb, scale)) {
      fprintf(stderr, "pet_sim: could not write %s: %s\n", shot, strerror(errno));
      return 1;
    }
    printf("wrote %s (%s, %d frames, emotion %s%s%s)\n", shot, app::species(), frames,
           app::emotionName(app::emotion()),
           app::baby() ? ", baby" : "", app::away() ? ", away" : "");
    return 0;
  }

  // Interactive: the mouse is the finger. It "points" while held, or while it
  // moves; the rig holds the gaze ~1.5 s after it stops.
  uint32_t drawn = 0, t0 = SDL_GetTicks();
  lv_display_add_event_cb(disp, [](lv_event_t* e) { (*(uint32_t*)lv_event_get_user_data(e))++; },
                          LV_EVENT_RENDER_READY, &drawn);
  lv_point_t last;
  lv_indev_get_point(mouse, &last);
  while (true) {
    const uint32_t now = SDL_GetTicks();
    for (SDL_Keycode k : s_keys)
      if (!handleKey(k, now)) return 0;
    s_keys.clear();
    lv_point_t p;
    lv_indev_get_point(mouse, &p);
    const bool pressed = lv_indev_get_state(mouse) == LV_INDEV_STATE_PRESSED;
    const bool moved = p.x != last.x || p.y != last.y;
    last = p;
    RigInput in;
    in.now_ms = now;
    in.pointer = pressed || moved;
    in.pressed = pressed;
    in.px = p.x;
    in.py = p.y;
    app::tick(in);
    lv_timer_handler();
    if (now - t0 >= 3000) {
      printf("fps %.1f (frames redrawn; idle frames are skipped)\n", drawn * 1000.0 / (now - t0));
      drawn = 0;
      t0 = now;
    }
    SDL_Delay(5);
  }
}
