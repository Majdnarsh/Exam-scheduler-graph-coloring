// DataStore.h - reads and writes every part of the system as JSON files.
//
//   data/students.json   data/courses.json   data/exams.json
//   data/timetable.json  data/settings.json  data/group.json
#pragma once

#include <string>
#include <vector>
#include "Course.h"
#include "Exam.h"
#include "Group.h"
#include "SlotCalendar.h"
#include "Student.h"
#include "json.hpp"

class DataStore {
public:
    explicit DataStore(const std::string& folder = "data");

    const std::string& folder() const { return folder_; }
    bool hasData() const;   // true if students.json exists

    // Each load returns false (and leaves the vector empty) if the file is missing or broken.
    bool loadStudents(std::vector<Student>& out) const;
    bool loadCourses(std::vector<Course>& out) const;
    bool loadExams(std::vector<Exam>& out) const;
    bool loadSettings(SlotCalendar& out) const;
    bool loadGroup(Group& out) const;
    bool loadTimetable(nlohmann::ordered_json& out) const;

    bool saveStudents(const std::vector<Student>& v) const;
    bool saveCourses(const std::vector<Course>& v) const;
    bool saveExams(const std::vector<Exam>& v) const;
    bool saveSettings(const SlotCalendar& c) const;
    bool saveGroup(const Group& g) const;
    bool saveTimetable(const nlohmann::ordered_json& t) const;

    bool writeText(const std::string& fileName, const std::string& text) const;
    bool loadFile(const std::string& fileName, nlohmann::ordered_json& out) const { return readJson(fileName, out); }
    bool saveFile(const std::string& fileName, const nlohmann::ordered_json& j) const { return writeJson(fileName, j); }

private:
    bool readJson(const std::string& file, nlohmann::ordered_json& out) const;
    bool writeJson(const std::string& file, const nlohmann::ordered_json& j) const;
    std::string path(const std::string& file) const;

    std::string folder_;
};
