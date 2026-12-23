#pragma once
#include <stdint.h>

// The home town's hourly forecast and what the grove shows from it (real-weather D4, D8). Hardware-free,
// native-tested (test/test_forecast). io/weather reads and keeps it; main draws exactly what look() says.
namespace forecast {

constexpr int HOURS_MIN = 24, HOURS_MAX = 54;   // fewer usable hours: not an answer
constexpr int BODY_MAX = 3072;                  // the CSV is about 1.4 KB
constexpr int WINDY_KMH = 45;                   // gusts from here on
constexpr int COLD_C = 5, HOT_C = 25;           // a beanie day up to here, a sun hat day from here

enum class Sky : uint8_t { Clear, Few, Overcast, Rain, Snow };
Sky skyOf(int wmoCode);

// Saved as is ("weather"/"fc"): append only. All zero = none.
struct Forecast {
  uint32_t firstHour;          // unix time / 3600 of hour 0
  int16_t  lat10, lon10;       // the position it is for, in tenths of a degree
  uint16_t maxDay;             // the grove day dayMax belongs to (0 = none yet)
  int8_t   dayMax;
  uint8_t  count;              // hours, consecutive
  uint8_t  sky[HOURS_MAX];     // Sky, + WINDY
  int8_t   temp[HOURS_MAX];    // whole degrees C
};
static_assert(sizeof(Forecast) == 120, "Forecast is a saved layout");
constexpr uint8_t WINDY = 0x80;

bool valid(const Forecast& f);                  // a loaded record: the count and every hour in range
bool covers(const Forecast& f, int64_t utc);    // that moment's hour is in it

// The CSV of https://api.open-meteo.com with hourly=weather_code,temperature_2m,wind_gusts_10m&timeformat=unixtime,
// byte by byte. Strict: a gap, a strange line or number, or too many hours refuses the whole answer.
class Parser {
 public:
  bool feed(char c);                            // false = refused (and it stays so)
  bool finish(int16_t lat10, int16_t lon10, Forecast& out);   // the end of the answer; false = not usable, `out` untouched
 private:
  bool line();
  Forecast f_ = {};
  char buf_[112] = "";
  int  len_ = 0;
  bool rows_ = false, bad_ = false;
};

// What the grove shows at a moment.
struct Look {
  bool covered;                // false: no forecast for this hour, the rest is unset (the random weather shows)
  Sky  sky;                    // Overcast, Rain and Snow = the grey sky
  bool falling;                // drops (sky Rain) or flakes (sky Snow)
  bool blowing;                // leaves: windy and dry
  bool windy;                  // the grass bends further
  bool puddle, pile;           // they share one place: the pile wins
  bool rainbow;
};
// night: the care night window (nothing falls, blows or lies then); sunUp: between sunrise and sunset; tzMin: minutes
// east of UTC; dayStartMin: when a grove day starts, local (grove::DAY_START_MIN).
Look look(const Forecast& f, int64_t utc, int tzMin, int dayStartMin, bool night, bool sunUp);

// The highest temperature of `groveDay`, computed at its first look over the hours left of the local day and kept in
// the record, so an evening restart does not make a hot day mild. False = no forecast for now. changed: save it.
bool dayMax(Forecast& f, int64_t utc, int tzMin, uint16_t groveDay, int& maxC, bool& changed);

// Snow on the next local day between wake time and bedtime (minutes of the day).
bool snowTomorrow(const Forecast& f, int64_t utc, int tzMin, int wakeMin, int bedMin);

// What the weather puts in the thought bubble on a daydream's turn (real-weather D11).
enum class Thought : uint8_t { None, Beanie, SunHat, Snow };
struct ThoughtIn {
  bool hasMax; int maxC;       // dayMax
  bool beanie, sunHat;         // owned and not worn now
  bool snowTomorrow, snowTold; // told = already this evening
  bool hatTurn;                // hats take every second turn, so the day's idea keeps showing
  int  nowMin, bedMin;         // minutes of the day
};
constexpr int EVENING_MIN = 120;     // the snow cloud: the last two hours before bedtime
Thought thought(const ThoughtIn& in);

// Developer: one letter per hour from utc's, repeated to the end: C clear, F few clouds, O overcast, R rain, S snow,
// W windy (some clouds). False on another letter.
bool fromLetters(const char* letters, int64_t utc, int8_t tempC, int16_t lat10, int16_t lon10, Forecast& out);

}  // namespace forecast
