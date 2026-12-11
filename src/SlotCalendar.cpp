// SlotCalendar.cpp
#include "SlotCalendar.h"
#include <cstdio>
#include <sstream>

SlotCalendar::SlotCalendar()
    : times_{"08:00-10:00", "11:00-13:00", "14:00-16:00"}, startDate_("2027-01-11") {}

bool SlotCalendar::parseDate(const std::string& s, int& y, int& m, int& d) {
    std::istringstream in(s);
    char dash1 = 0, dash2 = 0;
    if (!(in >> y >> dash1 >> m >> dash2 >> d) || dash1 != '-' || dash2 != '-') return false;
    if (m < 1 || m > 12 || d < 1) return false;
    static const int mdays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    int maxDay = mdays[m - 1] + ((m == 2 && leap) ? 1 : 0);
    return d <= maxDay;
}

// Days since 1970-01-01 (algorithm by Howard Hinnant, public domain).
long long SlotCalendar::daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

void SlotCalendar::civilFromDays(long long z, int& y, int& m, int& d) {
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y = static_cast<int>(yoe) + static_cast<int>(era * 400) + (m <= 2);
}

int SlotCalendar::weekday(long long days) {
    // 1970-01-01 was a Thursday (4)
    long long w = (days + 4) % 7;
    return static_cast<int>(w < 0 ? w + 7 : w);
}

bool SlotCalendar::setStartDate(const std::string& s) {
    int y, m, d;
    if (!parseDate(s, y, m, d)) return false;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
    startDate_ = buf;
    return true;
}

// Walk forward from the start date, counting only exam days (optionally no Sundays).
static long long examDayToDays(const SlotCalendar& cal, int examDay) {
    int y, m, d;
    SlotCalendar::parseDate(cal.getStartDate(), y, m, d);
    long long days = SlotCalendar::daysFromCivil(y, m, d);
    if (cal.getSkipSundays())
        while (SlotCalendar::weekday(days) == 0) ++days;
    for (int i = 0; i < examDay; ++i) {
        ++days;
        if (cal.getSkipSundays())
            while (SlotCalendar::weekday(days) == 0) ++days;
    }
    return days;
}

std::string SlotCalendar::dateOf(int slot) const {
    int y, m, d;
    civilFromDays(examDayToDays(*this, dayIndex(slot)), y, m, d);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
    return buf;
}

std::string SlotCalendar::weekdayOf(int slot) const {
    static const char* names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    return names[weekday(examDayToDays(*this, dayIndex(slot)))];
}

std::string SlotCalendar::label(int slot) const {
    std::ostringstream os;
    os << "Slot " << slot + 1 << " | Day " << dayIndex(slot) + 1 << " | "
       << weekdayOf(slot) << " " << dateOf(slot) << " | " << timeOf(slot);
    return os.str();
}

nlohmann::ordered_json SlotCalendar::toJson() const {
    return { {"times", times_}, {"startDate", startDate_}, {"skipSundays", skipSundays_} };
}

SlotCalendar SlotCalendar::fromJson(const nlohmann::ordered_json& j) {
    SlotCalendar c;
    if (j.contains("times")) c.setTimes(j.at("times").get<std::vector<std::string>>());
    if (j.contains("startDate")) c.setStartDate(j.at("startDate").get<std::string>());
    c.setSkipSundays(j.value("skipSundays", true));
    return c;
}
