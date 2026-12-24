#include <unity.h>
#include <stdio.h>
#include <string.h>
#include "core/text.h"
#include "core/font_range.h"

static Lang s_bootLang;   // language() before any test touched it = the compiled default

void setUp(void) { setLanguage(Lang::NL); }
void tearDown(void) {}

void test_default_language_is_dutch(void) {
  TEST_ASSERT_EQUAL(int(Lang::NL), int(s_bootLang));
  TEST_ASSERT_EQUAL_STRING("ETEN", tr(TextId::BtnFeed));
  setLanguage(Lang::EN);
  TEST_ASSERT_EQUAL_STRING("FEED", tr(TextId::BtnFeed));
}

void test_play_templates_in_both_languages(void) {
  char b[48];
  snprintf(b, sizeof(b), tr(TextId::PlayCaught), 7);
  TEST_ASSERT_EQUAL_STRING("7 gevangen! Goed gedaan!", b);
  snprintf(b, sizeof(b), tr(TextId::TrickFlip), "oreo");
  TEST_ASSERT_EQUAL_STRING("oreo kan nu een salto!", b);
  snprintf(b, sizeof(b), tr(TextId::TrickPeekaboo), "Mochi");
  TEST_ASSERT_EQUAL_STRING("Mochi kan nu kiekeboe spelen!", b);
  setLanguage(Lang::EN);
  snprintf(b, sizeof(b), tr(TextId::TrickJump), "Mochi");
  TEST_ASSERT_EQUAL_STRING("Mochi learned the big jump!", b);
  snprintf(b, sizeof(b), tr(TextId::PlayCaught), 7);
  TEST_ASSERT_EQUAL_STRING("7 caught! Well done!", b);
}

// safer-choices D6: the naming question. 48 = the keypad's buffer; 8 accented letters are the longest name (16 bytes).
void test_name_question(void) {
  char b[48];
  TEST_ASSERT_LESS_THAN(sizeof(b), snprintf(b, sizeof(b), tr(TextId::NameAsk), "ëëëëëëëë"));
  snprintf(b, sizeof(b), tr(TextId::NameAsk), "Anaïsëlé");
  TEST_ASSERT_EQUAL_STRING("Heet ik Anaïsëlé?", b);
  setLanguage(Lang::EN);
  TEST_ASSERT_LESS_THAN(sizeof(b), snprintf(b, sizeof(b), tr(TextId::NameAsk), "ëëëëëëëë"));
  snprintf(b, sizeof(b), tr(TextId::NameAsk), "L");
  TEST_ASSERT_EQUAL_STRING("Am I called L?", b);
}

void test_empty_dutch_falls_back_to_english(void) {
  TEST_ASSERT_EQUAL_STRING("back", pickText(Lang::NL, "back", ""));
  TEST_ASSERT_EQUAL_STRING("back", pickText(Lang::NL, "back", nullptr));
  TEST_ASSERT_EQUAL_STRING("terug", pickText(Lang::NL, "back", "terug"));
}

// Decode one UTF-8 code point; returns its byte length, or 0 when malformed.
static unsigned utf8Next(const unsigned char* p, uint32_t& cp) {
  if (p[0] < 0x80) { cp = p[0]; return 1; }
  if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
    cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
    return cp >= 0x80 ? 2 : 0;
  }
  if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
    cp = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
    return cp >= 0x800 ? 3 : 0;
  }
  return 0;   // 4-byte sequences are never in the font range
}
static bool inFontRange(uint32_t cp) {
  for (const FontRange& r : FONT_RANGE_LIST) if (cp >= r.lo && cp <= r.hi) return true;
  return false;
}

// Every string is valid UTF-8 whose code points all sit in the converted Fredoka
// range (core/font_range.h): the guard that replaces LVGL's missing-glyph box.
void test_every_text_is_valid_utf8_in_font_range(void) {
  const Lang langs[] = {Lang::EN, Lang::NL};
  for (Lang l : langs) {
    setLanguage(l);
    for (unsigned i = 0; i < (unsigned)TextId::Count; i++) {
      const char* t = tr((TextId)i);
      TEST_ASSERT_NOT_NULL(t);
      TEST_ASSERT_TRUE(t[0] != '\0');
      for (const unsigned char* c = (const unsigned char*)t; *c;) {
        uint32_t cp = 0;
        const unsigned n = utf8Next(c, cp);
        TEST_ASSERT_TRUE_MESSAGE(n != 0, t);
        TEST_ASSERT_TRUE_MESSAGE(inFontRange(cp), t);
        c += n;
      }
    }
  }
}

// need-pacing D2: the refusal texts go through fx::say, which clips at 18 characters (all ASCII here, so bytes = characters).
void test_refusal_texts_fit_the_speech_bubble(void) {
  const Lang langs[] = {Lang::EN, Lang::NL};
  for (Lang l : langs) {
    setLanguage(l);
    TEST_ASSERT_TRUE(strlen(tr(TextId::SayFull)) <= 18);
    TEST_ASSERT_TRUE(strlen(tr(TextId::SayNotThirsty)) <= 18);
  }
  TEST_ASSERT_EQUAL_STRING("Ik zit vol!", tr(TextId::SayFull));
  TEST_ASSERT_EQUAL_STRING("Ik heb geen dorst!", tr(TextId::SayNotThirsty));
  setLanguage(Lang::EN);
  TEST_ASSERT_EQUAL_STRING("I'm full!", tr(TextId::SayFull));
  TEST_ASSERT_EQUAL_STRING("I'm not thirsty!", tr(TextId::SayNotThirsty));
}

// grove-and-rooms D4c: the room names, in rooms::Room order (Bedroom, Bathroom, Grove, Kitchen, Games corner).
void test_room_names_in_both_languages(void) {
  const TextId ids[] = {TextId::RoomBedroom, TextId::RoomBathroom, TextId::RoomGrove, TextId::RoomKitchen, TextId::RoomGames};
  const char* nl[] = {"Slaapkamer", "Badkamer", "Tuin", "Keuken", "Spelhoek"};
  const char* en[] = {"Bedroom", "Bathroom", "Grove", "Kitchen", "Games corner"};
  setLanguage(Lang::NL);
  for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL_STRING(nl[i], tr(ids[i]));
  setLanguage(Lang::EN);
  for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL_STRING(en[i], tr(ids[i]));
}

// grove-and-rooms D4c: the reveal banner and the unlock names (in grove::Unlock order), and banner + name fit
// fx::banner's 48-byte text.
void test_grove_texts_in_both_languages(void) {
  const TextId ids[] = {TextId::GroveGrew, TextId::GroveFlowers, TextId::GrovePond, TextId::GroveSwing, TextId::GroveTreehouse};
  const char* nl[] = {"Je tuin groeit!", "Bloemen", "Een vijver!", "Een schommel!", "Een boomhut!"};
  const char* en[] = {"Your grove grew!", "Flowers", "A pond!", "A swing!", "A treehouse!"};
  setLanguage(Lang::NL);
  for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL_STRING(nl[i], tr(ids[i]));
  for (int i = 1; i < 5; i++) TEST_ASSERT_TRUE(strlen(tr(TextId::GroveGrew)) + 1 + strlen(tr(ids[i])) < 48);
  setLanguage(Lang::EN);
  for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL_STRING(en[i], tr(ids[i]));
  for (int i = 1; i < 5; i++) TEST_ASSERT_TRUE(strlen(tr(TextId::GroveGrew)) + 1 + strlen(tr(ids[i])) < 48);
}

// battery-awareness D6: the empty stop's screen text, in both languages (the font-range test above covers its glyphs).
void test_charge_me_in_both_languages(void) {
  setLanguage(Lang::NL);
  TEST_ASSERT_EQUAL_STRING("Laad me op!", tr(TextId::ChargeMe));
  setLanguage(Lang::EN);
  TEST_ASSERT_EQUAL_STRING("Charge me!", tr(TextId::ChargeMe));
}

// style-reveal D2: the grown-up party's style banner, exact in both languages, and it fits the party's
// 48-byte buffer (fx::TEXT_MAX) even with an 8-letter name that is all accents (16 bytes).
void test_style_banners_fit(void) {
  const TextId ids[] = {TextId::LovesSparkly, TextId::LovesSporty, TextId::LovesSleepy, TextId::LovesFoodie};
  const char* nl[] = {"Mochi houdt van in bad gaan!", "Mochi houdt van spelen!", "Mochi houdt van verhaaltjes!",
                      "Mochi houdt van snoepjes!"};
  const char* en[] = {"Mochi loves bath time!", "Mochi loves to play!", "Mochi loves bedtime stories!",
                      "Mochi loves snacks!"};
  const char* longName = "\xC3\x89\xC3\xA9\xC3\xA8\xC3\xAA\xC3\xAB\xC3\xA0\xC3\xA7\xC3\xAF";   // "Ééèêëàçï"
  TEST_ASSERT_EQUAL(16, (int)strlen(longName));
  char b[64];
  for (int i = 0; i < 4; i++) {
    setLanguage(Lang::NL);
    snprintf(b, sizeof(b), tr(ids[i]), "Mochi");
    TEST_ASSERT_EQUAL_STRING(nl[i], b);
    snprintf(b, sizeof(b), tr(ids[i]), longName);
    TEST_ASSERT_TRUE_MESSAGE(strlen(b) <= 47, b);
    setLanguage(Lang::EN);
    snprintf(b, sizeof(b), tr(ids[i]), "Mochi");
    TEST_ASSERT_EQUAL_STRING(en[i], b);
    snprintf(b, sizeof(b), tr(ids[i]), longName);
    TEST_ASSERT_TRUE_MESSAGE(strlen(b) <= 47, b);
  }
}

// fresh-days-and-wardrobe D9: the milestone party's banner, exact in both languages, and it fits the party's
// 48-byte buffer (fx::TEXT_MAX) with an 8-letter name that is all accents (16 bytes), as the style banners do.
void test_milestone_banners_fit(void) {
  const TextId ids[] = {TextId::Milestone14, TextId::Milestone30, TextId::Milestone50, TextId::Milestone100};
  const char* nl[] = {"Mochi is 2 weken!", "Mochi is 1 maand!", "Mochi is 50 dagen!", "Mochi is 100 dagen!"};
  const char* en[] = {"Mochi is 2 weeks old!", "Mochi is 1 month old!", "Mochi is 50 days old!",
                      "Mochi is 100 days old!"};
  const char* longName = "\xC3\x89\xC3\xA9\xC3\xA8\xC3\xAA\xC3\xAB\xC3\xA0\xC3\xA7\xC3\xAF";   // "Ééèêëàçï"
  TEST_ASSERT_EQUAL(16, (int)strlen(longName));
  char b[64];
  for (int i = 0; i < 4; i++) {
    setLanguage(Lang::NL);
    snprintf(b, sizeof(b), tr(ids[i]), "Mochi");
    TEST_ASSERT_EQUAL_STRING(nl[i], b);
    snprintf(b, sizeof(b), tr(ids[i]), longName);
    TEST_ASSERT_TRUE_MESSAGE(strlen(b) <= 47, b);
    setLanguage(Lang::EN);
    snprintf(b, sizeof(b), tr(ids[i]), "Mochi");
    TEST_ASSERT_EQUAL_STRING(en[i], b);
    snprintf(b, sizeof(b), tr(ids[i]), longName);
    TEST_ASSERT_TRUE_MESSAGE(strlen(b) <= 47, b);
  }
}

// fresh-days-and-wardrobe D9: today's idea's happy banner and the present every 7 ideas, exact in both
// languages, and within the banner's 48-byte buffer with a 16-byte, 8-letter accented name.
void test_idea_banners_fit(void) {
  const TextId ids[] = {TextId::IdeaHappy, TextId::IdeaPresent};
  const char* nl[] = {"Mochi is zo blij!", "Een cadeautje voor Mochi!"};
  const char* en[] = {"Mochi is so happy!", "A present for Mochi!"};
  const char* enBao[] = {"Bao is so happy!", "A present for Bao!"};   // the spec's English scenarios
  const char* longName = "\xC3\x89\xC3\xA9\xC3\xA8\xC3\xAA\xC3\xAB\xC3\xA0\xC3\xA7\xC3\xAF";   // "Ééèêëàçï"
  TEST_ASSERT_EQUAL(16, (int)strlen(longName));
  char b[64];
  for (int i = 0; i < 2; i++) {
    setLanguage(Lang::NL);
    snprintf(b, sizeof(b), tr(ids[i]), "Mochi");
    TEST_ASSERT_EQUAL_STRING(nl[i], b);
    snprintf(b, sizeof(b), tr(ids[i]), longName);
    TEST_ASSERT_TRUE_MESSAGE(strlen(b) <= 47, b);
    setLanguage(Lang::EN);
    snprintf(b, sizeof(b), tr(ids[i]), "Mochi");
    TEST_ASSERT_EQUAL_STRING(en[i], b);
    snprintf(b, sizeof(b), tr(ids[i]), "Bao");
    TEST_ASSERT_EQUAL_STRING(enBao[i], b);
    snprintf(b, sizeof(b), tr(ids[i]), longName);
    TEST_ASSERT_TRUE_MESSAGE(strlen(b) <= 47, b);
  }
}

// welcome-home: the message while the pet is at grandma's and the banner when it is called home, exact in both
// languages; the banner stays within its 48-byte buffer.
void test_grandma_texts_in_both_languages(void) {
  TEST_ASSERT_EQUAL_STRING("Op vakantie bij oma! Tik op THUIS", tr(TextId::MsgGrandma));
  TEST_ASSERT_EQUAL_STRING("Het was leuk bij oma!", tr(TextId::HomeFromGrandma));
  TEST_ASSERT_TRUE(strlen(tr(TextId::HomeFromGrandma)) <= 47);
  setLanguage(Lang::EN);
  TEST_ASSERT_EQUAL_STRING("On holiday at grandma's! Tap HOME", tr(TextId::MsgGrandma));
  TEST_ASSERT_EQUAL_STRING("It was fun at grandma's!", tr(TextId::HomeFromGrandma));
  TEST_ASSERT_TRUE(strlen(tr(TextId::HomeFromGrandma)) <= 47);
}

int main(int, char**) {
  s_bootLang = language();
  UNITY_BEGIN();
  RUN_TEST(test_default_language_is_dutch);
  RUN_TEST(test_name_question);
  RUN_TEST(test_empty_dutch_falls_back_to_english);
  RUN_TEST(test_play_templates_in_both_languages);
  RUN_TEST(test_every_text_is_valid_utf8_in_font_range);
  RUN_TEST(test_room_names_in_both_languages);
  RUN_TEST(test_grove_texts_in_both_languages);
  RUN_TEST(test_charge_me_in_both_languages);
  RUN_TEST(test_refusal_texts_fit_the_speech_bubble);
  RUN_TEST(test_style_banners_fit);
  RUN_TEST(test_milestone_banners_fit);
  RUN_TEST(test_idea_banners_fit);
  RUN_TEST(test_grandma_texts_in_both_languages);
  return UNITY_END();
}
