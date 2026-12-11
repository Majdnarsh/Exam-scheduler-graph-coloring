// Group.h - personal component: the 3 group members and the university's
// real exam schedule for their courses (used for the comparison).
#pragma once

#include <string>
#include <vector>
#include "json.hpp"

struct UniversityExam {
    std::string courseCode;
    std::string date;   // "YYYY-MM-DD"
    std::string time;   // e.g. "08:00-10:00"

    nlohmann::ordered_json toJson() const { return { {"courseCode", courseCode}, {"date", date}, {"time", time} }; }
    static UniversityExam fromJson(const nlohmann::ordered_json& j) {
        return { j.at("courseCode").get<std::string>(), j.value("date", std::string()), j.value("time", std::string()) };
    }
};

class Group {
public:
    static const int kMembers = 3;

    const std::vector<std::string>& getMembers() const { return members_; }
    void setMembers(const std::vector<std::string>& ids) { members_ = ids; }
    bool isMember(const std::string& id) const {
        for (const auto& m : members_) if (m == id) return true;
        return false;
    }

    std::vector<UniversityExam>& universitySchedule() { return university_; }
    const std::vector<UniversityExam>& universitySchedule() const { return university_; }
    const UniversityExam* findUniversityExam(const std::string& code) const {
        for (const auto& u : university_) if (u.courseCode == code) return &u;
        return nullptr;
    }

    nlohmann::ordered_json toJson() const {
        nlohmann::ordered_json uni = nlohmann::ordered_json::array();
        for (const auto& u : university_) uni.push_back(u.toJson());
        return { {"members", members_}, {"universitySchedule", uni} };
    }
    static Group fromJson(const nlohmann::ordered_json& j) {
        Group g;
        if (j.contains("members")) g.members_ = j.at("members").get<std::vector<std::string>>();
        if (j.contains("universitySchedule"))
            for (const auto& u : j.at("universitySchedule")) g.university_.push_back(UniversityExam::fromJson(u));
        return g;
    }

private:
    std::vector<std::string> members_;        // student IDs
    std::vector<UniversityExam> university_;
};
