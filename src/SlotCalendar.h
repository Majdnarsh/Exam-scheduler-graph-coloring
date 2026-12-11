// SlotCalendar.h - turns a slot number (graph colour) into a real day and time.
// Example with 3 slots per day: slot 0 = Day 1 08:00, slot 1 = Day 1 11:00,
// slot 2 = Day 1 14:00, slot 3 = Day 2 08:00, ...
#pragma once

#include <string>
#include <vector>
#include "json.hpp"

class SlotCalendar {
public:
    SlotCalendar();

    int getSlotsPerDay() const { return static_cast<int>(times_.size()); }
    const std::vector<std::string>& getTimes() const { return times_; }
    const std::string& getStartDate() const { return startDate_; }
    bool getSkipSundays() const { return skipSundays_; }

    void setTimes(const std::vector<std::string>& times) { if (!times.empty()) times_ = times; }
    bool setStartDate(const std::string& yyyyMmDd);   // false if the date is invalid
    void setSkipSundays(bool skip) { skipSundays_ = skip; }

    int dayIndex(int slot) const { return slot / getSlotsPerDay(); }   // 0-based exam day
    std::string timeOf(int slot) const { return times_[slot % getSlotsPerDay()]; }
    std::string dateOf(int slot) const;      // e.g. "2027-01-11"
    std::string weekdayOf(int slot) const;   // e.g. "Mon"
    std::string label(int slot) const;       // e.g. "Slot 4 | Day 2 | Tue 2027-01-12 | 08:00-10:00"

    nlohmann::ordered_json toJson() const;
    static SlotCalendar fromJson(const nlohmann::ordered_json& j);

    // Small date helpers (public so other parts of the program can reuse them)
    static bool parseDate(const std::string& s, int& y, int& m, int& d);
    static long long daysFromCivil(int y, int m, int d);
    static void civilFromDays(long long z, int& y, int& m, int& d);
    static int weekday(long long days);       // 0 = Sunday ... 6 = Saturday

private:
    std::vector<std::string> times_;
    std::string startDate_;
    bool skipSundays_ = true;
};
