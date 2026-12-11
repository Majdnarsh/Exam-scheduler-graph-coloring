// Student.h - a student and the list of courses they are registered in.
#pragma once

#include <string>
#include <vector>
#include "json.hpp"

class Student {
public:
    Student() = default;
    Student(const std::string& id, const std::string& name, const std::string& major);

    // Getters
    const std::string& getId() const { return id_; }
    const std::string& getName() const { return name_; }
    const std::string& getMajor() const { return major_; }
    const std::vector<std::string>& getCourses() const { return courses_; }

    // Setters (the ID is the key, so it is not changed after creation)
    void setName(const std::string& name) { name_ = name; }
    void setMajor(const std::string& major) { major_ = major; }

    // Registrations
    bool isRegisteredIn(const std::string& courseCode) const;
    bool registerCourse(const std::string& courseCode);   // false if already registered
    bool dropCourse(const std::string& courseCode);       // false if not registered
    void renameCourse(const std::string& oldCode, const std::string& newCode);

    // JSON conversion
    nlohmann::ordered_json toJson() const;
    static Student fromJson(const nlohmann::ordered_json& j);

private:
    std::string id_;
    std::string name_;
    std::string major_;
    std::vector<std::string> courses_;   // course codes
};
