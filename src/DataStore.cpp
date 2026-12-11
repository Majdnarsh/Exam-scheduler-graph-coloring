// DataStore.cpp
#include "DataStore.h"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;
using json = nlohmann::ordered_json;

DataStore::DataStore(const std::string& folder) : folder_(folder) {
    std::error_code ec;
    fs::create_directories(folder_, ec);
}

std::string DataStore::path(const std::string& file) const {
    return (fs::path(folder_) / file).string();
}

bool DataStore::hasData() const {
    return fs::exists(path("students.json"));
}

bool DataStore::readJson(const std::string& file, json& out) const {
    std::ifstream in(path(file));
    if (!in) return false;
    try {
        in >> out;
        return true;
    } catch (const json::exception& e) {
        std::cerr << "  [!] Could not parse " << path(file) << ": " << e.what() << "\n";
        return false;
    }
}

bool DataStore::writeJson(const std::string& file, const json& j) const {
    std::ofstream out(path(file));
    if (!out) {
        std::cerr << "  [!] Could not write " << path(file) << "\n";
        return false;
    }
    out << j.dump(2) << "\n";   // pretty print with 2-space indent
    return true;
}

bool DataStore::writeText(const std::string& fileName, const std::string& text) const {
    std::ofstream out(path(fileName));
    if (!out) return false;
    out << text;
    return true;
}

// ---------- generic helpers for "array of objects" files ----------
template <typename T>
static bool loadArray(const json& j, std::vector<T>& out) {
    out.clear();
    if (!j.is_array()) return false;
    try {
        for (const auto& item : j) out.push_back(T::fromJson(item));
    } catch (const json::exception& e) {
        std::cerr << "  [!] Bad record in JSON: " << e.what() << "\n";
        return false;
    }
    return true;
}

template <typename T>
static json toArray(const std::vector<T>& v) {
    json arr = json::array();
    for (const auto& x : v) arr.push_back(x.toJson());
    return arr;
}

// ---------- loads ----------
bool DataStore::loadStudents(std::vector<Student>& out) const {
    json j; return readJson("students.json", j) && loadArray(j, out);
}
bool DataStore::loadCourses(std::vector<Course>& out) const {
    json j; return readJson("courses.json", j) && loadArray(j, out);
}
bool DataStore::loadExams(std::vector<Exam>& out) const {
    json j; return readJson("exams.json", j) && loadArray(j, out);
}
bool DataStore::loadSettings(SlotCalendar& out) const {
    json j;
    if (!readJson("settings.json", j)) return false;
    out = SlotCalendar::fromJson(j);
    return true;
}
bool DataStore::loadGroup(Group& out) const {
    json j;
    if (!readJson("group.json", j)) return false;
    out = Group::fromJson(j);
    return true;
}
bool DataStore::loadTimetable(json& out) const {
    return readJson("timetable.json", out);
}

// ---------- saves ----------
bool DataStore::saveStudents(const std::vector<Student>& v) const { return writeJson("students.json", toArray(v)); }
bool DataStore::saveCourses(const std::vector<Course>& v) const { return writeJson("courses.json", toArray(v)); }
bool DataStore::saveExams(const std::vector<Exam>& v) const { return writeJson("exams.json", toArray(v)); }
bool DataStore::saveSettings(const SlotCalendar& c) const { return writeJson("settings.json", c.toJson()); }
bool DataStore::saveGroup(const Group& g) const { return writeJson("group.json", g.toJson()); }
bool DataStore::saveTimetable(const json& t) const { return writeJson("timetable.json", t); }
