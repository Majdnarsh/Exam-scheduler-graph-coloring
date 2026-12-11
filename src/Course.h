// Course.h - a university course.
// Registrations are stored on the Student side (each student keeps a list of
// course codes), so there is one source of truth for "who takes what".
#pragma once

#include <string>
#include "json.hpp"

class Course {
public:
    Course() = default;
    Course(const std::string& code, const std::string& name, int credits, const std::string& instructor);

    const std::string& getCode() const { return code_; }
    const std::string& getName() const { return name_; }
    int getCredits() const { return credits_; }
    const std::string& getInstructor() const { return instructor_; }

    void setCode(const std::string& code) { code_ = code; }
    void setName(const std::string& name) { name_ = name; }
    void setCredits(int credits) { credits_ = credits; }
    void setInstructor(const std::string& instructor) { instructor_ = instructor; }

    nlohmann::ordered_json toJson() const;
    static Course fromJson(const nlohmann::ordered_json& j);

private:
    std::string code_;
    std::string name_;
    int credits_ = 3;
    std::string instructor_;
};
