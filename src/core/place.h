#pragma once
#include <stdint.h>

// The home town a grown-up picked on the setup page (real-weather D5, D7). The page is not trusted: ranges, lengths
// and text are checked here. Hardware-free, native-tested (test/test_place).
namespace place {

// Saved as is (NVS "setup"/"place"): append only. country "" = none.
struct Place {
  char    country[3];          // ISO 3166 code, two capitals
  char    name[81];            // UTF-8, at most NAME_CHARS characters
  char    region[49];          // province or region, "" = unknown
  char    postcode[13];        // "" = unknown
  int16_t lat100, lon100;      // hundredths of a degree
};
static_assert(sizeof(Place) == 150, "Place is a saved layout");
constexpr int NAME_CHARS = 40;

// What a Save does with it. text: the form's field, nullptr = not sent (the full form on the pet's own network).
enum class Action : uint8_t { Keep, Clear, Same, New, Bad };
// "" clears; "BE|Gent|Oost-Vlaanderen|9000|51.05|3.72" = country, name, region, postcode, latitude, longitude.
// `out` is set for Same (the stored town again) and New.
Action parse(const char* text, const Place& stored, Place& out);

bool valid(const Place& p);                      // also for a loaded record
int  tenths(int hundredths);                     // to a tenth of a degree, half up: what a weather request shows
bool drawable(const char* utf8);                 // every character is in the screen's fonts (core/font_range)

}  // namespace place
