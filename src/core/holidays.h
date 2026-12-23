#pragma once
#include <stdint.h>
#include "care.h"

// The school holidays of the region a grown-up chose (school-holidays D1-D3): the service's CSV, the saved record, and
// how found and typed dates go together. Neither the service nor the setup page is trusted: every date is checked
// here. Hardware-free, native-tested (test/test_holidays).
namespace holidays {

constexpr int FOUND_MAX = 16;            // found ranges kept: the first ones by date
constexpr int LINE_DAYS_MAX = 120;       // one holiday in the answer; a longer one makes it unusable
constexpr int BODY_MAX = 65536;          // the largest answer seen is 7.6 KB

enum class Kind : uint8_t { Country, Group, Subdivision };   // what the service calls the region; saved

// Saved as is (NVS "setup"/"hols"): append only. country "" = no region.
struct Record {
  char    country[3];                    // ISO 3166 code, two capitals
  uint8_t kind;                          // Kind
  char    code[12];                      // the service's code, UTF-8 ("BE-NL", "AT-KÄ"); the country's own for Kind::Country
  uint8_t count, pad[3];
  care::DateRange found[FOUND_MAX];      // by date, not overlapping
};
static_assert(sizeof(Record) == 148, "Record is a saved layout");
static_assert(care::MAX_BREAKS >= 6 + FOUND_MAX, "the schedule holds the typed and the found ranges");

bool valid(const Record& r);             // a loaded record: the region, and every date
bool sameRegion(const Record& a, const Record& b);

// Adds a range to a list that is sorted and doesn't overlap, joined with those it overlaps. Returns the new count;
// when the list is full, the latest one falls off.
int add(care::DateRange* list, int n, int max, care::DateRange r);

// The typed ranges of `s` win: every found range that overlaps one is left out, the others follow them.
void merge(care::Schedule& s, const Record& r);

// The CSV of https://openholidaysapi.org/SchoolHolidays, byte by byte: its second and third column are the first and last
// day. Strict: a strange header, date or line, or an answer cut off in a line, refuses the whole of it.
class Parser {
 public:
  bool feed(char c);                     // false = refused (and it stays so)
  bool finish(Record& r);                // the end of the answer: true = r's found ranges replaced; false = refused, or no holidays in it (r untouched)
  bool refused() const { return bad_; }
 private:
  bool field();
  bool line();
  care::DateRange list_[FOUND_MAX] = {}, row_ = {};
  int  n_ = 0, bytes_ = 0, col_ = 0, cols_ = 0, len_ = 0;   // cols_: the header's, 0 = not read yet
  char buf_[12] = "";
  bool quoted_ = false, any_ = false, bad_ = false;          // any_: something stands on this line
};

// The request's address: base + the region + 400 days from `today` (yyyymmdd). false = it doesn't fit.
constexpr int DAYS_AHEAD = 400;
bool address(const Record& r, const char* base, uint32_t today, char* out, int size);

// What a Save does with it. region: the form's field, nullptr = not sent (the full form on the pet's own network).
enum class Action : uint8_t { Keep, Clear, Same, New, Bad };
// "" clears; "BE|G|BE-NL" = country, kind (C, G, S), code. dates: "2026-12-21/2027-01-03,...", what the page found.
// `out` is set for Same (the stored region again: its known dates stay when the page's aren't usable) and New.
Action parse(const char* region, const char* dates, const Record& stored, Record& out);

}  // namespace holidays
