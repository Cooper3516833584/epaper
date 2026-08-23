#include "calendar_math.h"

namespace CalendarMath {

bool isLeapYear(int year) {
    return (year % 400 == 0) ||
           ((year % 4 == 0) && (year % 100 != 0));
}

int daysInMonth(int year, int month) {
    static const uint8_t days[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (month < 1 || month > 12) return 0;
    if (month == 2 && isLeapYear(year)) return 29;
    return days[month - 1];
}

int weekdayOfDate(int year, int month, int day) {
    if (month < 1 || month > 12 || day < 1 ||
        day > daysInMonth(year, month)) {
        return -1;
    }

    // Gregorian calendar, with Sunday = 0. Keeping this calculation
    // independent of the ESP8266 timezone avoids weekday drift at boundaries.
    static const int offsets[] = {0, 3, 2, 5, 0, 3,
                                  5, 1, 4, 6, 2, 4};
    if (month < 3) --year;
    return (year + year / 4 - year / 100 + year / 400 +
            offsets[month - 1] + day) % 7;
}

CalendarMonth buildMonth(int year, int month) {
    CalendarMonth result;
    result.year = year;
    result.month = month;
    result.days = daysInMonth(year, month);
    result.firstWeekday = weekdayOfDate(year, month, 1);
    return result;
}

int dayAtCell(const CalendarMonth& month, int cellIndex) {
    if (cellIndex < 0 || cellIndex >= 42) return 0;
    const int day = cellIndex - month.firstWeekday + 1;
    return (day >= 1 && day <= month.days) ? day : 0;
}

} // namespace CalendarMath
