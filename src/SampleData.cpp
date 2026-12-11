// SampleData.cpp
#include "SampleData.h"

namespace SampleData {

void fill(std::vector<Student>& students, std::vector<Course>& courses,
          std::vector<Exam>& exams, Group& group) {
    students.clear();
    courses.clear();
    exams.clear();
    group = Group();

    courses = {
        {"CENG300", "Data Structures & Algorithms", 3, "Dr. Haddad"},
        {"CENG310", "Database Systems", 3, "Dr. Khoury"},
        {"CENG320", "Computer Architecture", 3, "Dr. Saad"},
        {"CENG330", "Operating Systems", 3, "Dr. Nassar"},
        {"CENG340", "Computer Networks", 3, "Dr. Fares"},
        {"CENG350", "Software Engineering", 3, "Dr. Aoun"},
        {"CENG360", "Microprocessors", 3, "Dr. Saad"},
        {"CENG370", "Signals & Systems", 3, "Dr. Rizk"},
        {"MATH270", "Linear Algebra", 3, "Dr. Daher"},
        {"MATH280", "Probability & Statistics", 3, "Dr. Daher"},
        {"ENGL201", "Technical Writing", 2, "Ms. Karam"},
        {"PHYS210", "Physics II", 3, "Dr. Hayek"},
    };

    auto add = [&](const char* id, const char* name, const char* major, std::vector<const char*> list) {
        Student s(id, name, major);
        for (const char* c : list) s.registerCourse(c);
        students.push_back(s);
    };

    // --- Group members (replace with your group's real data) ---
    add("S101", "Group Member 1", "Computer Engineering", {"CENG300", "CENG310", "CENG320", "MATH280", "ENGL201"});
    add("S102", "Group Member 2", "Computer Engineering", {"CENG300", "CENG310", "CENG330", "MATH270", "CENG370"});
    add("S103", "Group Member 3", "Computer Engineering", {"CENG310", "CENG320", "CENG340", "MATH280", "CENG360"});

    // --- Other students in the faculty ---
    add("S201", "Ali Hassan", "Computer Engineering", {"CENG330", "CENG340", "CENG350", "MATH280"});
    add("S202", "Maya Khoury", "Computer Science", {"CENG300", "CENG350", "MATH270", "PHYS210"});
    add("S203", "Karim Haddad", "Computer Engineering", {"CENG320", "CENG360", "CENG370", "PHYS210"});
    add("S204", "Lea Saliba", "Communications Eng.", {"CENG340", "CENG370", "MATH270", "ENGL201"});
    add("S205", "Omar Itani", "Computer Science", {"CENG310", "CENG350", "ENGL201"});
    add("S206", "Nour Abboud", "Computer Engineering", {"CENG330", "CENG360", "MATH280"});
    add("S207", "Rami Zein", "Electrical Eng.", {"CENG320", "PHYS210", "MATH270"});
    add("S208", "Sara Mansour", "Computer Science", {"CENG300", "CENG340", "ENGL201"});
    add("S209", "Hadi Chami", "Computer Engineering", {"CENG350", "CENG370", "MATH280"});

    for (const auto& c : courses)
        exams.emplace_back("EX-" + c.getCode(), c.getCode(), c.getCredits() == 2 ? 90 : 120, "Final");

    group.setMembers({"S101", "S102", "S103"});

    // The university's published final-exam schedule for the group's courses
    // (example values - replace with the real schedule).
    group.universitySchedule() = {
        {"CENG300", "2027-01-11", "08:00-10:00"},
        {"MATH270", "2027-01-11", "14:00-16:00"},
        {"CENG310", "2027-01-12", "11:00-13:00"},
        {"CENG340", "2027-01-13", "08:00-10:00"},
        {"CENG330", "2027-01-13", "11:00-13:00"},
        {"CENG320", "2027-01-14", "08:00-10:00"},
        {"CENG370", "2027-01-15", "14:00-16:00"},
        {"MATH280", "2027-01-16", "08:00-10:00"},
        {"CENG360", "2027-01-18", "11:00-13:00"},
        {"ENGL201", "2027-01-19", "08:00-10:00"},
    };
}

}  // namespace SampleData
