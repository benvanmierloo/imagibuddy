#pragma once
#include <stdint.h>

// The school holidays, read once a night for the chosen region (school-holidays D3). The record itself is
// settings::school(). Any failure, and an answer without holidays, leaves it as it was.

#ifndef HOLIDAYS_URL    // https://host[:port]/path without a query, so a test build can point at another server
#define HOLIDAYS_URL "https://openholidaysapi.org/SchoolHolidays"
#endif

namespace school_holidays {

// One request (io/https_get: its conditions hold here too) within budgetMs. Only with a school region and the synced
// clock. True = the kept list changed: the schedule must be read again.
bool fetch(uint32_t budgetMs);

}  // namespace school_holidays
