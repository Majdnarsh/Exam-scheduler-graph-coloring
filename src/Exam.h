// Exam.h - an examination for one course.
// In the conflict graph every Exam is one vertex.
#pragma once

#include <string>
#include "json.hpp"

class Exam {
public:
    Exam() = default;
    Exam(const std::string& id, const std::string& courseCode, int durationMinutes, const std::string& type);

    const std::string& getId() const { return id_; }
    const std::string& getCourseCode() const { return courseCode_; }
    int getDuration() const { return duration_; }
    const std::string& getType() const { return type_; }
    int getSlot() const { return slot_; }              // -1 = not scheduled yet
    bool isScheduled() const { return slot_ >= 0; }

    void setCourseCode(const std::string& code) { courseCode_ = code; }
    void setDuration(int minutes) { duration_ = minutes; }
    void setType(const std::string& type) { type_ = type; }
    void setSlot(int slot) { slot_ = slot; }

    nlohmann::ordered_json toJson() const;
    static Exam fromJson(const nlohmann::ordered_json& j);

private:
    std::string id_;
    std::string courseCode_;
    int duration_ = 120;
    std::string type_ = "Final";
    int slot_ = -1;
};
