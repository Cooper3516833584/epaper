#pragma once

#include "models.h"

namespace CalendarMath {

bool isLeapYear(int year);
int daysInMonth(int year, int month);
int weekdayOfDate(int year, int month, int day);
CalendarMonth buildMonth(int year, int month);
int dayAtCell(const CalendarMonth& month, int cellIndex);

} // namespace CalendarMath
