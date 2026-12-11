// Student.cpp
#include "Student.h"
#include <algorithm>

Student::Student(const std::string& id, const std::string& name, const std::string& major)
    : id_(id), name_(name), major_(major) {}

bool Student::isRegisteredIn(const std::string& courseCode) const {
    return std::find(courses_.begin(), courses_.end(), courseCode) != courses_.end();
}

bool Student::registerCourse(const std::string& courseCode) {
    if (isRegisteredIn(courseCode)) return false;
    courses_.push_back(courseCode);
    return true;
}

bool Student::dropCourse(const std::string& courseCode) {
    auto it = std::find(courses_.begin(), courses_.end(), courseCode);
    if (it == courses_.end()) return false;
    courses_.erase(it);
    return true;
}

void Student::renameCourse(const std::string& oldCode, const std::string& newCode) {
    for (auto& c : courses_)
        if (c == oldCode) c = newCode;
}

nlohmann::ordered_json Student::toJson() const {
    return { {"id", id_}, {"name", name_}, {"major", major_}, {"courses", courses_} };
}

Student Student::fromJson(const nlohmann::ordered_json& j) {
    Student s(j.at("id").get<std::string>(),
              j.value("name", std::string()),
              j.value("major", std::string()));
    if (j.contains("courses"))
        for (const auto& c : j.at("courses")) s.registerCourse(c.get<std::string>());
    return s;
}
