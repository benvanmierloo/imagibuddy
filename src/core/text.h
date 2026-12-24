#pragma once
#include <stdint.h>

// Compiled NL/EN string table (ui-text, kind-care-rules D13). Hardware-free,
// native-tested. Every user-visible string goes through tr(id); animal display
// names stay out of the table. Table text is UTF-8 and may use any glyph in the
// Fredoka range (core/font_range.h: ASCII, Latin-1 letters, curly quotes); test_text guards it.

enum class Lang : uint8_t { NL, EN };

enum class TextId : uint16_t {
  BtnFeed, BtnDrink, BtnPlay, BtnClean,
  MeterHunger, MeterThirst, MeterFun, MeterClean,
  CtxHome, CtxMeds, CtxBed, CtxSnack,
  MsgSchool, MsgGrandma, MsgNapped,
  PickChoose, PickBack, PickMore, PickSwapping,
  // first-time-setup screens (the language screen's two names are fixed, D12)
  SetupNext, SetupWait, SetupJoin1, SetupJoin2, SetupPassword, SetupJoin3, SetupOpenPage, SetupDataHint,
  // the Wi-Fi check, Later, settings mode (first-time-setup groups 4-5)
  SetupJoining, SetupConnected, SetupTimeIs, SetupFailed, SetupFailHint, SetupFix, SetupOffline,
  SetupLater, SetupLaterAsk, SetupYes, SetupCancel, SetupBack,
  // step two on the home network, the way out without it, and the end (two-step-setup D6)
  SetupSettings, SetupHomeWifi, SetupScanStep2, SetupScanThen, SetupOrType, SetupNotWorking, SetupHelpWhy, SetupHelpOwn,
  SetupTryAgain, SetupNoInternet, SetupStep2, SetupRest, SetupDone, SetupSun, SetupRestarting, SetupLaterAskClock,
  // grown-ups' settings confirm + the BOOT button (D13)
  GrownupsAsk, GrownupsOpen, BootHintSettings, BootHintErase, EraseTitle, EraseInfo, EraseHold,
  // seasons / special days (candy-redesign D11): BdayNamed takes the child's name (%s)
  BdayNamed, Bday, NewYear,
  // life stages (hatch-and-grow): the egg hint and the hatch banner
  EggHint, Hatched,
  // the naming keyboard (hatch-and-grow group 3)
  NameTitle, NameOk, NameAbc,
  // safer-choices D6: OK asks the name back (%s = the typed name) before it is saved
  NameAsk,
  // play-and-games (D10b): PlayCaught takes the count (%d), the Trick* banners the pet's name (%s)
  // (books-tricks-wishes D10: the five book tricks, TrickWink..TrickJump, in Trick order)
  PlayCatch, PlayMemory, PlayQuick, PlayCaught, PlayAllPairs, PlayNewBest, PlayTryAgain,
  PlayHihi, PlayScrub, PlaySqueaky, TrickFlip, TrickDance,
  TrickWink, TrickBow, TrickPeekaboo, TrickWiggle, TrickJump, PlaySleeping,
  // need-pacing D2: the pet's say() bubble when a meal/snack or a drink is refused (each <= 18 characters, fx::say's clip)
  SayFull, SayNotThirsty,
  // growing up (hatch-and-grow group 5): the party banners take the pet's name (%s);
  // AgeFmt takes the day number ("dag 1"; no stage word, the top bar has no room for it)
  GrewKid, GrewTeen, GrewAdult,
  // style-reveal D1: the grown-up party's second banner, what the pet loves (%s = its name); in Style order
  LovesSparkly, LovesSporty, LovesSleepy, LovesFoodie,
  AgeFmt,
  // the picker gear's hint after a tap (the settings need a 3 s hold)
  PickGearHint,
  // the picker's confirm before an unhatched animal's egg starts (it says what will happen; the egg screen has a back arrow)
  PickEggAsk, PickEggYes,
  // grove-and-rooms D4c: the room names, in rooms::Room order (shown briefly in the top bar's badge)
  RoomBedroom, RoomBathroom, RoomGrove, RoomKitchen, RoomGames,
  // grove-and-rooms D4c, D13: the morning reveal's banner and the unlock names, in grove::Unlock order
  GroveGrew, GroveFlowers, GrovePond, GroveSwing, GroveTreehouse,
  // battery-awareness D6: the empty stop's screen, shown with the big plug
  ChargeMe,
  // fresh-days-and-wardrobe D9: the milestone party's banner (%s = the pet's name), in milestone order (day 14/30/50/100)
  Milestone14, Milestone30, Milestone50, Milestone100,
  // fresh-days-and-wardrobe D5, D9: today's idea came true, and every 7th one's present (%s = the pet's name)
  IdeaHappy, IdeaPresent,
  // welcome-home D5: the banner when the child calls the pet home from grandma's (the pet speaks: no name)
  HomeFromGrandma,
  Count
};

const char* tr(TextId id);        // current language; empty/missing NL -> EN; never null
void setLanguage(Lang l);         // runtime override (call ui::relabel() after)
Lang language();                  // starts at UI_DEFAULT_LANG (care_config.h)

// The lookup rule tr() uses, exposed so the EN fallback is testable.
const char* pickText(Lang l, const char* en, const char* nl);
