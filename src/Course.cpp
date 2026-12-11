// Course.cpp
#include "Course.h"

Course::Course(const std::string& code, const std::string& name, int credits, const std::string& instructor)
    : code_(code), name_(name), credits_(credits), instructor_(instructor) {}

nlohmann::ordered_json Course::toJson() const {
    return { {"code", code_}, {"name", name_}, {"credits", credits_}, {"instructor", instructor_} };
}

Course Course::fromJson(const nlohmann::ordered_json& j) {
    return Course(j.at("code").get<std::string>(),
                  j.value("name", std::string()),
                  j.value("credits", 3),
                  j.value("instructor", std::string()));
}
