// Exam.cpp
#include "Exam.h"

Exam::Exam(const std::string& id, const std::string& courseCode, int durationMinutes, const std::string& type)
    : id_(id), courseCode_(courseCode), duration_(durationMinutes), type_(type) {}

nlohmann::ordered_json Exam::toJson() const {
    return { {"id", id_}, {"courseCode", courseCode_}, {"duration", duration_},
             {"type", type_}, {"slot", slot_} };
}

Exam Exam::fromJson(const nlohmann::ordered_json& j) {
    Exam e(j.at("id").get<std::string>(),
           j.at("courseCode").get<std::string>(),
           j.value("duration", 120),
           j.value("type", std::string("Final")));
    e.setSlot(j.value("slot", -1));
    return e;
}
