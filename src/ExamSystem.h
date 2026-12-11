// ExamSystem.h - the application: keeps all data in STL containers and
// drives the console menus.
#pragma once

#include <map>
#include <string>
#include <vector>
#include "Course.h"
#include "DataStore.h"
#include "Exam.h"
#include "Group.h"
#include "HttpServer.h"
#include "Scheduler.h"
#include "SlotCalendar.h"
#include "Student.h"

class ExamSystem {
public:
    explicit ExamSystem(const std::string& dataFolder = "data");
    void run();
    void runWebGui();    // starts the local web server and opens the GUI (WebApi.cpp)

private:
    // ----- data -----
    DataStore store_;
    std::vector<Student> students_;
    std::vector<Course> courses_;
    std::vector<Exam> exams_;
    SlotCalendar calendar_;
    Group group_;
    std::string lastOrdering_;
    std::map<std::string, int> groupSlots_;   // exam ID -> slot in the group timetable
    std::vector<std::string> lastOrderIds_;   // order used by the last timetable (exam IDs)
    std::vector<std::string> groupOrderIds_;  // order used by the last group timetable
    std::string groupOrdering_;
    HttpServer* server_ = nullptr;            // set while the GUI is running

    // ----- lookups -----
    Student* findStudent(const std::string& id);
    Course* findCourse(const std::string& code);
    Exam* findExam(const std::string& id);
    std::string courseName(const std::string& code) const;

    // ----- loading / saving -----
    void loadAll();
    void saveAll();
    void loadSampleData();

    // ----- menus -----
    void studentMenu();
    void courseMenu();
    void examMenu();
    void conflictMenu();
    void timetableMenu();
    void groupMenu();
    void settingsMenu();

    // ----- students -----
    void addStudent();
    void listStudents();
    void viewStudent();
    void modifyStudent();
    void deleteStudent();

    // ----- courses & registrations -----
    void addCourse();
    void listCourses();
    void modifyCourse();
    void deleteCourse();
    void registerStudent();
    void dropRegistration();
    void listCourseStudents();

    // ----- exams -----
    void createExam();
    void listExams();
    void modifyExam();
    void deleteExam();

    // ----- conflicts -----
    std::string buildConflictReport(const std::vector<Exam>& exams,
                                    const std::vector<Student>& students,
                                    const std::string& title) const;
    void showConflictGraph(const std::vector<Exam>& exams, const std::vector<Student>& students) const;

    // ----- scheduling -----
    Ordering askOrdering(unsigned& seed);
    void generateTimetable();
    void viewTimetable();
    void viewStudentTimetable();
    void printTimetable(const std::vector<Exam>& exams, const std::vector<int>& slots,
                        const Scheduler& sch) const;
    void printPersonalTimetable(const Student& s, const std::vector<Exam>& exams,
                                const std::vector<int>& slots) const;
    void orderingExperiment(const std::vector<Exam>& exams, const std::vector<Student>& students,
                            const std::string& title);
    void coloringDemo();
    void applyTimetable(const Scheduler& sch, const ScheduleResult& r);
    void applyGroupTimetable(const std::vector<Exam>& ge, const Scheduler& sch, const ScheduleResult& r);

    // ----- web interface: JSON API used by the GUI (WebApi.cpp) -----
    HttpResponse handleRequest(const HttpRequest& req);
    nlohmann::ordered_json stateJson() const;
    nlohmann::ordered_json groupJson() const;
    HttpResponse ok(const std::string& message, const std::vector<std::string>& explain);
    void explainGraphChange(std::vector<std::string>& ex, int examsBefore, int edgesBefore) const;
    HttpResponse apiStudents(const std::string& method, const std::string& id, const nlohmann::ordered_json& body);
    HttpResponse apiCourses(const std::string& method, const std::string& code, const nlohmann::ordered_json& body);
    HttpResponse apiExams(const std::string& method, const std::string& id, const nlohmann::ordered_json& body);
    HttpResponse apiRegistration(const nlohmann::ordered_json& body);
    HttpResponse apiSchedule(const nlohmann::ordered_json& body, bool group);
    HttpResponse apiExperiment(const nlohmann::ordered_json& body);
    HttpResponse apiSettings(const nlohmann::ordered_json& body);
    HttpResponse apiGroupMembers(const nlohmann::ordered_json& body);
    HttpResponse apiUniversity(const nlohmann::ordered_json& body);

    // ----- personal component (group) -----
    std::vector<Student> groupStudents() const;
    std::vector<Exam> groupExams() const;
    void setGroupMembers();
    void showGroupOverview();
    void generateGroupTimetable();
    void manageUniversitySchedule();
    void compareWithUniversity();
};
