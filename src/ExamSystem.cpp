// ExamSystem.cpp - menus and features of the Smart University Exam Scheduling System.
#include "ExamSystem.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "ConsoleIO.h"
#include "SampleData.h"

using namespace io;
using json = nlohmann::ordered_json;

// =====================================================================
//  Construction, lookups, load / save
// =====================================================================

ExamSystem::ExamSystem(const std::string& dataFolder) : store_(dataFolder) {
    loadAll();
}

Student* ExamSystem::findStudent(const std::string& id) {
    for (auto& s : students_) if (s.getId() == id) return &s;
    return nullptr;
}

Course* ExamSystem::findCourse(const std::string& code) {
    for (auto& c : courses_) if (c.getCode() == code) return &c;
    return nullptr;
}

Exam* ExamSystem::findExam(const std::string& id) {
    for (auto& e : exams_) if (e.getId() == id) return &e;
    return nullptr;
}

std::string ExamSystem::courseName(const std::string& code) const {
    for (const auto& c : courses_) if (c.getCode() == code) return c.getName();
    return "(unknown course)";
}

void ExamSystem::loadAll() {
    store_.loadStudents(students_);
    store_.loadCourses(courses_);
    store_.loadExams(exams_);
    store_.loadSettings(calendar_);
    store_.loadGroup(group_);
    json t;
    if (store_.loadTimetable(t)) {
        lastOrdering_ = t.value("ordering", std::string());
        if (t.contains("order")) lastOrderIds_ = t["order"].get<std::vector<std::string>>();
    }
    json gt;
    if (store_.loadFile("group_timetable.json", gt) && gt.contains("entries")) {
        groupOrdering_ = gt.value("ordering", std::string());
        for (const auto& e : gt["entries"]) groupSlots_[e.at("examId").get<std::string>()] = e.at("slot").get<int>() - 1;
        if (gt.contains("order")) groupOrderIds_ = gt["order"].get<std::vector<std::string>>();
    }
}

void ExamSystem::saveAll() {
    bool ok = store_.saveStudents(students_) && store_.saveCourses(courses_) &&
              store_.saveExams(exams_) && store_.saveSettings(calendar_) && store_.saveGroup(group_);
    std::cout << (ok ? "  All data saved to the '" + store_.folder() + "' folder (JSON).\n"
                     : "  [!] Some files could not be saved.\n");
}

void ExamSystem::loadSampleData() {
    SampleData::fill(students_, courses_, exams_, group_);
    groupSlots_.clear();
    groupOrderIds_.clear();
    groupOrdering_.clear();
    lastOrdering_.clear();
    lastOrderIds_.clear();
    store_.saveFile("timetable.json", json::object());
    store_.saveFile("group_timetable.json", json::object());
    saveAll();
    std::cout << "  Sample data loaded: " << students_.size() << " students, " << courses_.size()
              << " courses, " << exams_.size() << " exams.\n";
}

// =====================================================================
//  Main menu
// =====================================================================

void ExamSystem::run() {
    try {
        header("SMART UNIVERSITY EXAM SCHEDULING SYSTEM  (Graph Colouring)");
        if (students_.empty() && courses_.empty() && exams_.empty()) {
            std::cout << "No data found in '" << store_.folder() << "'.\n";
            if (askYesNo("Load the sample data set?")) loadSampleData();
        } else {
            std::cout << "Loaded " << students_.size() << " students, " << courses_.size()
                      << " courses and " << exams_.size() << " exams from JSON.\n";
        }

        while (true) {
            header("MAIN MENU");
            std::cout << " 1. Students\n"
                         " 2. Courses & registrations\n"
                         " 3. Examinations\n"
                         " 4. Conflict detection & reports\n"
                         " 5. Timetable (generate / view)\n"
                         " 6. Exam-ordering experiment\n"
                         " 7. Group component (our real exams)\n"
                         " 8. Time-slot settings\n"
                         " 9. Graph colouring demo (examples from the notes)\n"
                         "10. Save all data\n"
                         "11. Reset to sample data\n"
                         "12. Open the graphical interface (GUI)\n"
                         " 0. Save and exit\n";
            int choice = askInt("Choice: ", 0, 12);
            switch (choice) {
            case 1: studentMenu(); break;
            case 2: courseMenu(); break;
            case 3: examMenu(); break;
            case 4: conflictMenu(); break;
            case 5: timetableMenu(); break;
            case 6: orderingExperiment(exams_, students_, "ALL EXAMS"); break;
            case 7: groupMenu(); break;
            case 8: settingsMenu(); break;
            case 9: coloringDemo(); break;
            case 10: saveAll(); break;
            case 11:
                if (askYesNo("This replaces ALL current data. Continue?")) loadSampleData();
                break;
            case 12: runWebGui(); break;
            case 0:
                saveAll();
                std::cout << "Goodbye!\n";
                return;
            }
        }
    } catch (const InputEnded&) {
        std::cout << "\n(Input ended - saving and exiting.)\n";
        saveAll();
    }
}

// =====================================================================
//  Students
// =====================================================================

void ExamSystem::studentMenu() {
    while (true) {
        header("STUDENTS");
        std::cout << "1. Add student\n2. View all students\n3. View student details\n"
                     "4. Modify student\n5. Delete student\n0. Back\n";
        switch (askInt("Choice: ", 0, 5)) {
        case 1: addStudent(); break;
        case 2: listStudents(); break;
        case 3: viewStudent(); break;
        case 4: modifyStudent(); break;
        case 5: deleteStudent(); break;
        case 0: return;
        }
    }
}

void ExamSystem::addStudent() {
    std::string id = askId("Student ID: ");
    if (findStudent(id)) { std::cout << "  A student with this ID already exists.\n"; return; }
    std::string name = askRequired("Full name: ");
    std::string major = ask("Major: ");
    students_.emplace_back(id, name, major);

    std::string list = ask("Register in courses now? Enter codes separated by commas (or Enter to skip): ");
    for (const auto& code : splitList(list)) {
        if (findCourse(code)) students_.back().registerCourse(code);
        else std::cout << "  Skipped unknown course " << code << "\n";
    }
    store_.saveStudents(students_);
    std::cout << "  Student " << id << " added.\n";
}

void ExamSystem::listStudents() {
    header("ALL STUDENTS (" + std::to_string(students_.size()) + ")");
    std::cout << std::left << std::setw(8) << "ID" << std::setw(22) << "Name" << std::setw(22)
              << "Major" << "Courses\n" << std::string(64, '-') << "\n";
    for (const auto& s : students_) {
        std::cout << std::setw(8) << s.getId() << std::setw(22) << s.getName().substr(0, 21)
                  << std::setw(22) << s.getMajor().substr(0, 21);
        for (size_t i = 0; i < s.getCourses().size(); ++i)
            std::cout << (i ? ", " : "") << s.getCourses()[i];
        std::cout << (group_.isMember(s.getId()) ? "  [group]" : "") << "\n";
    }
}

void ExamSystem::viewStudent() {
    Student* s = findStudent(askId("Student ID: "));
    if (!s) { std::cout << "  Student not found.\n"; return; }
    std::cout << "\n  ID    : " << s->getId() << "\n  Name  : " << s->getName()
              << "\n  Major : " << s->getMajor() << "\n  Courses:\n";
    for (const auto& code : s->getCourses()) std::cout << "    - " << code << "  " << courseName(code) << "\n";
    if (s->getCourses().empty()) std::cout << "    (none)\n";
}

void ExamSystem::modifyStudent() {
    Student* s = findStudent(askId("Student ID to modify: "));
    if (!s) { std::cout << "  Student not found.\n"; return; }
    std::cout << "  (Press Enter to keep the current value)\n";
    s->setName(askKeep("  Name", s->getName()));
    s->setMajor(askKeep("  Major", s->getMajor()));
    store_.saveStudents(students_);
    std::cout << "  Student updated.\n";
}

void ExamSystem::deleteStudent() {
    std::string id = askId("Student ID to delete: ");
    auto it = std::find_if(students_.begin(), students_.end(),
                           [&](const Student& s) { return s.getId() == id; });
    if (it == students_.end()) { std::cout << "  Student not found.\n"; return; }
    if (!askYesNo("Delete " + it->getName() + "?")) return;
    students_.erase(it);
    store_.saveStudents(students_);
    std::cout << "  Student deleted. Regenerate the timetable to reflect the change.\n";
}

// =====================================================================
//  Courses & registrations
// =====================================================================

void ExamSystem::courseMenu() {
    while (true) {
        header("COURSES & REGISTRATIONS");
        std::cout << "1. Add course\n2. View all courses\n3. Modify course\n4. Delete course\n"
                     "5. Register student in course\n6. Drop a registration\n"
                     "7. View students in a course\n0. Back\n";
        switch (askInt("Choice: ", 0, 7)) {
        case 1: addCourse(); break;
        case 2: listCourses(); break;
        case 3: modifyCourse(); break;
        case 4: deleteCourse(); break;
        case 5: registerStudent(); break;
        case 6: dropRegistration(); break;
        case 7: listCourseStudents(); break;
        case 0: return;
        }
    }
}

void ExamSystem::addCourse() {
    std::string code = askId("Course code (e.g. CENG300): ");
    if (findCourse(code)) { std::cout << "  Course already exists.\n"; return; }
    std::string name = askRequired("Course name: ");
    int credits = askInt("Credits (1-6): ", 1, 6);
    std::string instructor = ask("Instructor: ");
    courses_.emplace_back(code, name, credits, instructor);
    store_.saveCourses(courses_);
    std::cout << "  Course added.\n";
    if (askYesNo("Create its final exam now?")) {
        std::string id = "EX-" + code;
        if (findExam(id)) id += "-2";
        exams_.emplace_back(id, code, 120, "Final");
        store_.saveExams(exams_);
        std::cout << "  Exam " << id << " created (120 min).\n";
    }
}

void ExamSystem::listCourses() {
    header("ALL COURSES (" + std::to_string(courses_.size()) + ")");
    std::cout << std::left << std::setw(10) << "Code" << std::setw(30) << "Name" << std::setw(5)
              << "Cr" << std::setw(12) << "Students" << "Instructor\n" << std::string(70, '-') << "\n";
    for (const auto& c : courses_) {
        int n = static_cast<int>(std::count_if(students_.begin(), students_.end(),
                                               [&](const Student& s) { return s.isRegisteredIn(c.getCode()); }));
        std::cout << std::setw(10) << c.getCode() << std::setw(30) << c.getName().substr(0, 29)
                  << std::setw(5) << c.getCredits() << std::setw(12) << n << c.getInstructor() << "\n";
    }
}

void ExamSystem::modifyCourse() {
    Course* c = findCourse(askId("Course code to modify: "));
    if (!c) { std::cout << "  Course not found.\n"; return; }
    std::cout << "  (Press Enter to keep the current value)\n";
    c->setName(askKeep("  Name", c->getName()));
    std::string cr = askKeep("  Credits", std::to_string(c->getCredits()));
    try { c->setCredits(std::stoi(cr)); } catch (...) { std::cout << "  Credits unchanged.\n"; }
    c->setInstructor(askKeep("  Instructor", c->getInstructor()));
    store_.saveCourses(courses_);
    std::cout << "  Course updated.\n";
}

void ExamSystem::deleteCourse() {
    std::string code = askId("Course code to delete: ");
    auto it = std::find_if(courses_.begin(), courses_.end(),
                           [&](const Course& c) { return c.getCode() == code; });
    if (it == courses_.end()) { std::cout << "  Course not found.\n"; return; }
    if (!askYesNo("Delete course " + code + ", its exams and all registrations?")) return;
    courses_.erase(it);
    for (auto& s : students_) s.dropCourse(code);
    exams_.erase(std::remove_if(exams_.begin(), exams_.end(),
                                [&](const Exam& e) { return e.getCourseCode() == code; }),
                 exams_.end());
    saveAll();
    std::cout << "  Course, its exams and its registrations were removed.\n";
}

void ExamSystem::registerStudent() {
    Student* s = findStudent(askId("Student ID: "));
    if (!s) { std::cout << "  Student not found.\n"; return; }
    for (const auto& code : splitList(askRequired("Course code(s), comma separated: "))) {
        if (!findCourse(code)) std::cout << "  " << code << ": no such course.\n";
        else if (!s->registerCourse(code)) std::cout << "  " << code << ": already registered.\n";
        else std::cout << "  " << code << ": registered.\n";
    }
    store_.saveStudents(students_);
}

void ExamSystem::dropRegistration() {
    Student* s = findStudent(askId("Student ID: "));
    if (!s) { std::cout << "  Student not found.\n"; return; }
    std::string code = askId("Course code to drop: ");
    std::cout << (s->dropCourse(code) ? "  Registration removed.\n" : "  Student is not registered in that course.\n");
    store_.saveStudents(students_);
}

void ExamSystem::listCourseStudents() {
    std::string code = askId("Course code: ");
    if (!findCourse(code)) { std::cout << "  Course not found.\n"; return; }
    std::cout << "\n  Students in " << code << " - " << courseName(code) << ":\n";
    int n = 0;
    for (const auto& s : students_)
        if (s.isRegisteredIn(code)) { std::cout << "    " << s.getId() << "  " << s.getName() << "\n"; ++n; }
    std::cout << "  Total: " << n << "\n";
}

// =====================================================================
//  Exams
// =====================================================================

void ExamSystem::examMenu() {
    while (true) {
        header("EXAMINATIONS");
        std::cout << "1. Create exam\n2. View all exams\n3. Modify exam\n4. Delete exam\n0. Back\n";
        switch (askInt("Choice: ", 0, 4)) {
        case 1: createExam(); break;
        case 2: listExams(); break;
        case 3: modifyExam(); break;
        case 4: deleteExam(); break;
        case 0: return;
        }
    }
}

void ExamSystem::createExam() {
    std::string code = askId("Course code: ");
    if (!findCourse(code)) { std::cout << "  Course not found. Add the course first.\n"; return; }
    std::string def = "EX-" + code;
    std::string id = upper(ask("Exam ID [" + def + "]: "));
    if (id.empty()) id = def;
    if (findExam(id)) { std::cout << "  Exam ID already used.\n"; return; }
    int dur = askInt("Duration in minutes (30-240): ", 30, 240);
    std::string type = ask("Type (Final/Midterm) [Final]: ");
    exams_.emplace_back(id, code, dur, type.empty() ? "Final" : type);
    store_.saveExams(exams_);
    std::cout << "  Exam created.\n";
}

void ExamSystem::listExams() {
    Scheduler sch;
    sch.build(exams_, students_);
    header("ALL EXAMS (" + std::to_string(exams_.size()) + ")");
    std::cout << std::left << std::setw(14) << "Exam ID" << std::setw(10) << "Course" << std::setw(28)
              << "Name" << std::setw(8) << "Type" << std::setw(6) << "Min" << std::setw(9) << "Students"
              << std::setw(10) << "Conflicts" << "Slot\n" << std::string(92, '-') << "\n";
    for (int i = 0; i < static_cast<int>(exams_.size()); ++i) {
        const Exam& e = exams_[i];
        std::cout << std::setw(14) << e.getId() << std::setw(10) << e.getCourseCode() << std::setw(28)
                  << courseName(e.getCourseCode()).substr(0, 27) << std::setw(8) << e.getType()
                  << std::setw(6) << e.getDuration() << std::setw(9) << sch.studentCount(i)
                  << std::setw(10) << sch.graph().degree(i)
                  << (e.isScheduled() ? std::to_string(e.getSlot() + 1) : "-") << "\n";
    }
}

void ExamSystem::modifyExam() {
    Exam* e = findExam(askId("Exam ID to modify: "));
    if (!e) { std::cout << "  Exam not found.\n"; return; }
    std::cout << "  (Press Enter to keep the current value)\n";
    std::string code = upper(askKeep("  Course code", e->getCourseCode()));
    if (findCourse(code)) e->setCourseCode(code);
    else std::cout << "  Unknown course - course unchanged.\n";
    std::string dur = askKeep("  Duration (min)", std::to_string(e->getDuration()));
    try { e->setDuration(std::stoi(dur)); } catch (...) {}
    e->setType(askKeep("  Type", e->getType()));
    std::string slot = askKeep("  Slot number (0 = unscheduled)", std::to_string(e->getSlot() + 1));
    try { e->setSlot(std::stoi(slot) - 1); } catch (...) {}
    store_.saveExams(exams_);
    std::cout << "  Exam updated. (Use the conflict report to check a manually changed slot.)\n";
}

void ExamSystem::deleteExam() {
    std::string id = askId("Exam ID to delete: ");
    auto it = std::find_if(exams_.begin(), exams_.end(), [&](const Exam& e) { return e.getId() == id; });
    if (it == exams_.end()) { std::cout << "  Exam not found.\n"; return; }
    if (!askYesNo("Delete exam " + id + "?")) return;
    exams_.erase(it);
    store_.saveExams(exams_);
    std::cout << "  Exam deleted.\n";
}

// =====================================================================
//  Conflict detection & reports
// =====================================================================

void ExamSystem::conflictMenu() {
    while (true) {
        header("CONFLICT DETECTION & REPORTS");
        std::cout << "1. Full conflict report (also saved to conflict_report.txt)\n"
                     "2. Show the conflict graph (adjacency list)\n"
                     "3. Check if two exams conflict\n0. Back\n";
        int c = askInt("Choice: ", 0, 3);
        if (c == 0) return;
        if (c == 1) {
            std::string rep = buildConflictReport(exams_, students_, "CONFLICT REPORT - ALL EXAMS");
            std::cout << rep;
            if (store_.writeText("conflict_report.txt", rep))
                std::cout << "\n  Saved to " << store_.folder() << "/conflict_report.txt\n";
        } else if (c == 2) {
            showConflictGraph(exams_, students_);
        } else {
            Scheduler sch;
            sch.build(exams_, students_);
            int a = sch.indexOf(askId("First exam ID: "));
            int b = sch.indexOf(askId("Second exam ID: "));
            if (a < 0 || b < 0) { std::cout << "  Exam not found.\n"; continue; }
            if (!sch.graph().hasEdge(a, b)) { std::cout << "  No conflict: these exams may share a slot.\n"; continue; }
            for (const auto& cf : sch.conflicts())
                if ((cf.examA == std::min(a, b)) && (cf.examB == std::max(a, b))) {
                    std::cout << "  CONFLICT - shared students (" << cf.students.size() << "): ";
                    for (size_t i = 0; i < cf.students.size(); ++i) std::cout << (i ? ", " : "") << cf.students[i];
                    std::cout << "\n";
                }
        }
    }
}

std::string ExamSystem::buildConflictReport(const std::vector<Exam>& exams,
                                            const std::vector<Student>& students,
                                            const std::string& title) const {
    Scheduler sch;
    sch.build(exams, students);
    const Graph& g = sch.graph();
    std::ostringstream os;
    os << std::string(64, '=') << "\n  " << title << "\n" << std::string(64, '=') << "\n";
    os << "Exams (vertices)     : " << g.size() << "\n";
    os << "Conflicts (edges)    : " << g.edgeCount() << "\n";
    int maxDeg = 0;
    for (int v = 0; v < g.size(); ++v) maxDeg = std::max(maxDeg, g.degree(v));
    os << "Max conflicts/exam   : " << maxDeg << "  (greedy never needs more than "
       << maxDeg + 1 << " slots)\n\n";

    os << "1) CONFLICTING EXAM PAIRS (cannot be at the same time)\n";
    auto list = sch.conflicts();
    if (list.empty()) os << "   none\n";
    for (const auto& c : list) {
        os << "   " << std::left << std::setw(13) << sch.examId(c.examA) << "<-> " << std::setw(13)
           << sch.examId(c.examB) << " shared students (" << c.students.size() << "): ";
        for (size_t i = 0; i < c.students.size(); ++i) os << (i ? ", " : "") << c.students[i];
        os << "\n";
    }

    os << "\n2) EXAMS RANKED BY NUMBER OF CONFLICTS\n";
    std::vector<int> idx(g.size());
    for (int i = 0; i < g.size(); ++i) idx[i] = i;
    std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) { return g.degree(a) > g.degree(b); });
    for (int v : idx)
        os << "   " << std::left << std::setw(13) << sch.examId(v) << std::setw(30)
           << courseName(sch.courseOf(v)).substr(0, 29) << g.degree(v) << " conflicts, "
           << sch.studentCount(v) << (sch.studentCount(v) == 1 ? " student\n" : " students\n");

    // Check the current slot assignment (if any) against the graph
    os << "\n3) CHECK OF THE CURRENT TIMETABLE\n";
    bool anyScheduled = false, allScheduled = true;
    for (const auto& e : exams) { anyScheduled |= e.isScheduled(); allScheduled &= e.isScheduled(); }
    if (!anyScheduled) {
        os << "   No timetable generated yet.\n";
    } else {
        int clashes = 0;
        for (const auto& c : list)
            if (exams[c.examA].isScheduled() && exams[c.examA].getSlot() == exams[c.examB].getSlot()) {
                ++clashes;
                os << "   CLASH: " << sch.examId(c.examA) << " and " << sch.examId(c.examB) << " are both in slot "
                   << exams[c.examA].getSlot() + 1 << "\n";
            }
        if (!allScheduled) os << "   Warning: some exams have no slot (regenerate the timetable).\n";
        if (clashes == 0) os << "   OK - no two conflicting exams share a time slot.\n";

        // Students with more than one exam on the same day (allowed, but worth reporting)
        os << "\n4) STUDENTS WITH 2+ EXAMS ON THE SAME DAY (not a clash, just heavy days)\n";
        int heavy = 0;
        for (const auto& s : students) {
            std::map<int, std::vector<std::string>> perDay;
            for (const auto& e : exams)
                if (e.isScheduled() && s.isRegisteredIn(e.getCourseCode()))
                    perDay[calendar_.dayIndex(e.getSlot())].push_back(e.getId());
            for (const auto& kv : perDay)
                if (kv.second.size() > 1) {
                    ++heavy;
                    os << "   " << s.getId() << " on Day " << kv.first + 1 << ": ";
                    for (size_t i = 0; i < kv.second.size(); ++i) os << (i ? ", " : "") << kv.second[i];
                    os << "\n";
                }
        }
        if (heavy == 0) os << "   none\n";
    }
    return os.str();
}

void ExamSystem::showConflictGraph(const std::vector<Exam>& exams, const std::vector<Student>& students) const {
    Scheduler sch;
    sch.build(exams, students);
    header("CONFLICT GRAPH (vertex = exam, edge = shared student)");
    for (int v = 0; v < sch.examCount(); ++v) {
        std::cout << "  " << std::left << std::setw(13) << sch.examId(v) << "(deg " << sch.graph().degree(v)
                  << ") -> ";
        bool first = true;
        for (int u : sch.graph().neighbors(v)) { std::cout << (first ? "" : ", ") << sch.examId(u); first = false; }
        if (first) std::cout << "(no conflicts)";
        std::cout << "\n";
    }
}

// =====================================================================
//  Timetable
// =====================================================================

void ExamSystem::timetableMenu() {
    while (true) {
        header("TIMETABLE");
        std::cout << "1. Generate timetable (greedy graph colouring)\n"
                     "2. View timetable by time slot\n"
                     "3. View one student's timetable\n0. Back\n";
        switch (askInt("Choice: ", 0, 3)) {
        case 1: generateTimetable(); break;
        case 2: viewTimetable(); break;
        case 3: viewStudentTimetable(); break;
        case 0: return;
        }
    }
}

Ordering ExamSystem::askOrdering(unsigned& seed) {
    std::cout << "\nExam ordering for the greedy algorithm:\n";
    for (int i = 1; i <= 6; ++i)
        std::cout << "  " << i << ". " << Scheduler::orderingName(static_cast<Ordering>(i)) << "\n";
    Ordering o = static_cast<Ordering>(askInt("Ordering: ", 1, 6));
    seed = 0;
    if (o == Ordering::Random) seed = static_cast<unsigned>(askInt("Random seed (any number): ", 0, 1000000));
    return o;
}

// Stores a generated timetable: slot of every exam + timetable.json
void ExamSystem::applyTimetable(const Scheduler& sch, const ScheduleResult& r) {
    for (size_t i = 0; i < exams_.size(); ++i) exams_[i].setSlot(r.slots[i]);
    lastOrdering_ = Scheduler::orderingName(r.ordering);
    lastOrderIds_.clear();
    for (int v : r.order) lastOrderIds_.push_back(exams_[v].getId());

    json t;
    t["ordering"] = lastOrdering_;
    t["slotsUsed"] = r.slotCount;
    t["daysUsed"] = r.slotCount ? calendar_.dayIndex(r.slotCount - 1) + 1 : 0;
    t["valid"] = sch.graph().isValidColoring(r.slots);
    t["order"] = lastOrderIds_;
    t["entries"] = json::array();
    for (int s = 0; s < r.slotCount; ++s)
        for (size_t i = 0; i < exams_.size(); ++i)
            if (r.slots[i] == s)
                t["entries"].push_back({ {"slot", s + 1}, {"day", calendar_.dayIndex(s) + 1},
                                         {"date", calendar_.dateOf(s)}, {"time", calendar_.timeOf(s)},
                                         {"examId", exams_[i].getId()}, {"courseCode", exams_[i].getCourseCode()},
                                         {"courseName", courseName(exams_[i].getCourseCode())},
                                         {"students", sch.studentCount(static_cast<int>(i))} });
    store_.saveTimetable(t);
    store_.saveExams(exams_);
}

// Stores a generated group timetable in memory and in group_timetable.json
void ExamSystem::applyGroupTimetable(const std::vector<Exam>& ge, const Scheduler& sch, const ScheduleResult& r) {
    groupSlots_.clear();
    groupOrderIds_.clear();
    for (size_t i = 0; i < ge.size(); ++i) groupSlots_[ge[i].getId()] = r.slots[i];
    for (int v : r.order) groupOrderIds_.push_back(ge[v].getId());
    groupOrdering_ = Scheduler::orderingName(r.ordering);

    json t;
    t["ordering"] = groupOrdering_;
    t["members"] = group_.getMembers();
    t["slotsUsed"] = r.slotCount;
    t["valid"] = sch.graph().isValidColoring(r.slots);
    t["order"] = groupOrderIds_;
    t["entries"] = json::array();
    for (size_t i = 0; i < ge.size(); ++i)
        t["entries"].push_back({ {"examId", ge[i].getId()}, {"courseCode", ge[i].getCourseCode()},
                                 {"slot", r.slots[i] + 1}, {"date", calendar_.dateOf(r.slots[i])},
                                 {"time", calendar_.timeOf(r.slots[i])} });
    store_.saveFile("group_timetable.json", t);
}

void ExamSystem::generateTimetable() {
    if (exams_.empty()) { std::cout << "  No exams to schedule.\n"; return; }
    unsigned seed;
    Ordering o = askOrdering(seed);
    bool trace = askYesNo("Show the step-by-step colouring?");

    Scheduler sch;
    sch.build(exams_, students_);
    ScheduleResult r = sch.schedule(o, seed, trace);

    if (trace) {
        header("STEP BY STEP - " + Scheduler::orderingName(o));
        for (size_t i = 0; i < r.trace.size(); ++i) std::cout << "  Step " << i + 1 << ": " << r.trace[i] << "\n";
    }
    applyTimetable(sch, r);

    printTimetable(exams_, r.slots, sch);
    std::cout << "\n  Saved to " << store_.folder() << "/timetable.json\n";
}

void ExamSystem::printTimetable(const std::vector<Exam>& exams, const std::vector<int>& slots,
                                const Scheduler& sch) const {
    int count = Graph::countColors(slots);
    header("EXAMINATION TIMETABLE");
    for (int s = 0; s < count; ++s) {
        std::cout << "\n  " << calendar_.label(s) << "\n";
        for (size_t i = 0; i < exams.size(); ++i)
            if (slots[i] == s)
                std::cout << "      " << std::left << std::setw(13) << exams[i].getId() << std::setw(30)
                          << courseName(exams[i].getCourseCode()).substr(0, 29) << sch.studentCount(static_cast<int>(i))
                          << (sch.studentCount(static_cast<int>(i)) == 1 ? " student\n" : " students\n");
    }
    std::cout << "\n  TOTAL TIME SLOTS REQUIRED: " << count << "  (over "
              << calendar_.dayIndex(count - 1) + 1 << " exam day(s), " << calendar_.getSlotsPerDay()
              << " slots per day)\n";
    std::cout << "  Valid (no student has two exams at once): "
              << (sch.graph().isValidColoring(slots) ? "YES" : "NO") << "\n";
}

void ExamSystem::viewTimetable() {
    std::vector<int> slots;
    for (const auto& e : exams_) slots.push_back(e.getSlot());
    if (exams_.empty() || std::any_of(slots.begin(), slots.end(), [](int s) { return s < 0; })) {
        std::cout << "  The timetable is missing or out of date (some exams have no slot). Generate it first.\n";
        return;
    }
    Scheduler sch;
    sch.build(exams_, students_);
    if (!lastOrdering_.empty()) std::cout << "  Generated with: " << lastOrdering_ << "\n";
    printTimetable(exams_, slots, sch);
    if (!sch.graph().isValidColoring(slots))
        std::cout << "  [!] Data changed since generation - regenerate the timetable.\n";
}

void ExamSystem::printPersonalTimetable(const Student& s, const std::vector<Exam>& exams,
                                        const std::vector<int>& slots) const {
    std::cout << "\n  " << s.getId() << " - " << s.getName() << "\n";
    std::vector<std::pair<int, const Exam*>> mine;
    for (size_t i = 0; i < exams.size(); ++i)
        if (s.isRegisteredIn(exams[i].getCourseCode()) && slots[i] >= 0) mine.push_back({slots[i], &exams[i]});
    std::sort(mine.begin(), mine.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    if (mine.empty()) { std::cout << "    (no scheduled exams)\n"; return; }
    for (const auto& p : mine)
        std::cout << "    " << std::left << std::setw(48) << calendar_.label(p.first) << p.second->getCourseCode()
                  << "  " << courseName(p.second->getCourseCode()) << "\n";
}

void ExamSystem::viewStudentTimetable() {
    const Student* s = findStudent(askId("Student ID: "));
    if (!s) { std::cout << "  Student not found.\n"; return; }
    std::vector<int> slots;
    for (const auto& e : exams_) slots.push_back(e.getSlot());
    printPersonalTimetable(*s, exams_, slots);
}

// =====================================================================
//  Ordering experiment
// =====================================================================

void ExamSystem::orderingExperiment(const std::vector<Exam>& exams, const std::vector<Student>& students,
                                    const std::string& title) {
    if (exams.empty()) { std::cout << "  No exams.\n"; return; }
    Scheduler sch;
    sch.build(exams, students);
    header("EXAM-ORDERING EXPERIMENT - " + title);
    std::cout << "  " << sch.examCount() << " exams, " << sch.graph().edgeCount() << " conflicts\n\n";
    std::cout << "  " << std::left << std::setw(40) << "Ordering" << std::setw(8) << "Slots" << "Order used\n"
              << "  " << std::string(90, '-') << "\n";
    for (int i = 1; i <= 6; ++i) {
        Ordering o = static_cast<Ordering>(i);
        if (o == Ordering::Random) continue;
        ScheduleResult r = sch.schedule(o);
        std::cout << "  " << std::setw(40) << Scheduler::orderingName(o) << std::setw(8) << r.slotCount;
        for (size_t k = 0; k < r.order.size() && k < 6; ++k) std::cout << (k ? " " : "") << sch.examId(r.order[k]);
        std::cout << (r.order.size() > 6 ? " ..." : "") << "\n";
    }

    int trials = askInt("\nHow many random orderings to try? (0-10000): ", 0, 10000);
    if (trials > 0) {
        std::map<int, int> histogram;
        int best = 1 << 30, worst = 0, bestSeed = 0;
        double sum = 0;
        for (int t = 0; t < trials; ++t) {
            int c = sch.schedule(Ordering::Random, static_cast<unsigned>(t)).slotCount;
            histogram[c]++;
            sum += c;
            if (c < best) { best = c; bestSeed = t; }
            worst = std::max(worst, c);
        }
        std::cout << "\n  Random orderings: best " << best << " (seed " << bestSeed << "), worst " << worst
                  << ", average " << std::fixed << std::setprecision(2) << sum / trials << "\n";
        std::cout.unsetf(std::ios::fixed);
        for (const auto& kv : histogram)
            std::cout << "    " << std::setw(3) << kv.first << " slots: " << std::setw(6) << kv.second << " "
                      << std::string(std::max(1, kv.second * 40 / trials), '#') << "\n";
    }

    if (askYesNo("\nTry your own exam order?")) {
        std::cout << "  Exam IDs: ";
        for (int v = 0; v < sch.examCount(); ++v) std::cout << (v ? ", " : "") << sch.examId(v);
        std::vector<std::string> ids = splitList(askRequired("\n  Enter the order (comma separated): "));
        std::vector<int> order;
        std::set<int> seen;
        for (const auto& id : ids) {
            int v = sch.indexOf(id);
            if (v < 0) std::cout << "  Ignored unknown exam " << id << "\n";
            else if (seen.insert(v).second) order.push_back(v);
        }
        for (int v = 0; v < sch.examCount(); ++v)       // anything not typed goes at the end
            if (!seen.count(v)) order.push_back(v);
        ScheduleResult r = sch.scheduleWithOrder(order, true);
        for (size_t i = 0; i < r.trace.size(); ++i) std::cout << "  Step " << i + 1 << ": " << r.trace[i] << "\n";
        std::cout << "  Your order needs " << r.slotCount << " time slots.\n";
    }
}

// =====================================================================
//  Graph colouring demo (the two examples from the explanation notes)
// =====================================================================

void ExamSystem::coloringDemo() {
    header("GRAPH COLOURING DEMO");
    static const char* colourNames[] = {"Red", "Blue", "Green", "Yellow", "Purple", "Orange"};

    auto runDemo = [&](const std::string& title, const Graph& g, const std::vector<std::string>& names,
                       const std::vector<int>& order) {
        std::vector<std::string> trace;
        std::vector<int> col = g.greedyColoring(order, &names, &trace);
        std::cout << "\n  " << title << "\n  Order: ";
        for (size_t i = 0; i < order.size(); ++i) std::cout << (i ? " -> " : "") << names[order[i]];
        std::cout << "\n";
        for (size_t i = 0; i < trace.size(); ++i) std::cout << "    " << i + 1 << ". " << trace[i] << "\n";
        std::cout << "  Result: ";
        for (int v : order) std::cout << names[v] << "=" << colourNames[col[v] % 6] << "  ";
        std::cout << "\n  Colours used: " << Graph::countColors(col) << "\n";
    };

    // Example 1: A, B, C form a triangle, D is connected only to A.
    Graph g1(4);
    g1.addEdge(0, 1); g1.addEdge(1, 2); g1.addEdge(0, 2); g1.addEdge(0, 3);
    runDemo("Example 1 - triangle A-B-C plus D connected to A", g1, {"A", "B", "C", "D"}, {0, 1, 2, 3});

    // Example 2: a path a-b-c-d. Good order -> 2 colours, bad order -> 3 colours.
    Graph g2(4);
    g2.addEdge(0, 1); g2.addEdge(1, 2); g2.addEdge(2, 3);
    runDemo("Example 2a - path a-b-c-d, good order", g2, {"a", "b", "c", "d"}, {0, 1, 2, 3});
    runDemo("Example 2b - same path, bad order (shows why order matters)", g2, {"a", "b", "c", "d"}, {0, 3, 1, 2});
    std::cout << "\n  (In the program each colour is a time slot: Slot 1 = first colour, etc.)\n";
}

// =====================================================================
//  Settings
// =====================================================================

void ExamSystem::settingsMenu() {
    while (true) {
        header("TIME-SLOT SETTINGS");
        std::cout << "  First exam day : " << calendar_.getStartDate() << "\n  Slots per day  : "
                  << calendar_.getSlotsPerDay() << " (";
        for (size_t i = 0; i < calendar_.getTimes().size(); ++i) std::cout << (i ? ", " : "") << calendar_.getTimes()[i];
        std::cout << ")\n  Skip Sundays   : " << (calendar_.getSkipSundays() ? "yes" : "no") << "\n\n";
        std::cout << "1. Change first exam day\n2. Change daily slot times\n3. Toggle skipping Sundays\n0. Back\n";
        int c = askInt("Choice: ", 0, 3);
        if (c == 0) return;
        if (c == 1) {
            if (!calendar_.setStartDate(askRequired("Date (YYYY-MM-DD): "))) std::cout << "  Invalid date.\n";
        } else if (c == 2) {
            int n = askInt("How many slots per day (1-6)? ", 1, 6);
            std::vector<std::string> times;
            for (int i = 0; i < n; ++i) times.push_back(askRequired("  Slot " + std::to_string(i + 1) + " time (e.g. 08:00-10:00): "));
            calendar_.setTimes(times);
        } else {
            calendar_.setSkipSundays(!calendar_.getSkipSundays());
        }
        store_.saveSettings(calendar_);
    }
}

// =====================================================================
//  Personal component - our group of 3
// =====================================================================

std::vector<Student> ExamSystem::groupStudents() const {
    std::vector<Student> out;
    for (const auto& id : group_.getMembers())
        for (const auto& s : students_)
            if (s.getId() == id) out.push_back(s);
    return out;
}

std::vector<Exam> ExamSystem::groupExams() const {
    std::vector<Student> members = groupStudents();
    std::vector<Exam> out;
    for (const auto& e : exams_)
        for (const auto& m : members)
            if (m.isRegisteredIn(e.getCourseCode())) { out.push_back(e); break; }
    return out;
}

void ExamSystem::groupMenu() {
    while (true) {
        header("GROUP COMPONENT - REAL EXAM SCHEDULING FOR OUR GROUP");
        std::cout << "  Members: ";
        if (group_.getMembers().empty()) std::cout << "(not set)";
        for (const auto& id : group_.getMembers()) {
            const Student* s = findStudent(id);
            std::cout << id << (s ? " " + s->getName() : " (missing)") << "   ";
        }
        std::cout << "\n\n1. Set the 3 group members\n"
                     "2. Members' courses and shared exams\n"
                     "3. Conflict report for the group's exams\n"
                     "4. Generate the personalised group timetable\n"
                     "5. Enter / view the university's actual exam schedule\n"
                     "6. Compare our timetable with the university's\n"
                     "7. Ordering experiment on the group's exams\n"
                     "0. Back\n";
        int c = askInt("Choice: ", 0, 7);
        if (c == 0) return;
        if (c != 1 && c != 5 && groupStudents().size() != Group::kMembers) {
            std::cout << "  Set the 3 group members first (option 1).\n";
            continue;
        }
        switch (c) {
        case 1: setGroupMembers(); break;
        case 2: showGroupOverview(); break;
        case 3: {
            std::vector<Exam> ge = groupExams();
            for (auto& e : ge) {   // use the group timetable slots in the check, if generated
                auto it = groupSlots_.find(e.getId());
                e.setSlot(it == groupSlots_.end() ? -1 : it->second);
            }
            std::string rep = buildConflictReport(ge, groupStudents(), "CONFLICT REPORT - OUR GROUP");
            std::cout << rep;
            store_.writeText("group_conflict_report.txt", rep);
            std::cout << "\n  Saved to " << store_.folder() << "/group_conflict_report.txt\n";
            break;
        }
        case 4: generateGroupTimetable(); break;
        case 5: manageUniversitySchedule(); break;
        case 6: compareWithUniversity(); break;
        case 7: orderingExperiment(groupExams(), groupStudents(), "OUR GROUP"); break;
        }
    }
}

void ExamSystem::setGroupMembers() {
    std::cout << "  Each member must already exist as a student with their real courses registered.\n";
    std::vector<std::string> ids;
    for (int i = 0; i < Group::kMembers; ++i) {
        std::string id = askId("  Member " + std::to_string(i + 1) + " student ID: ");
        if (!findStudent(id)) { std::cout << "  No such student. Add them in the Students menu first.\n"; return; }
        if (std::find(ids.begin(), ids.end(), id) != ids.end()) { std::cout << "  Duplicate member.\n"; return; }
        ids.push_back(id);
    }
    group_.setMembers(ids);
    groupSlots_.clear();
    store_.saveGroup(group_);
    std::cout << "  Group saved.\n";
}

void ExamSystem::showGroupOverview() {
    std::vector<Student> members = groupStudents();
    header("GROUP MEMBERS AND THEIR EXAMS");
    for (const auto& m : members) {
        std::cout << "  " << m.getId() << " - " << m.getName() << ": ";
        for (size_t i = 0; i < m.getCourses().size(); ++i) std::cout << (i ? ", " : "") << m.getCourses()[i];
        std::cout << "\n";
    }
    std::cout << "\n  Exams in common (taken by 2 or more members):\n";
    int common = 0;
    for (const auto& e : groupExams()) {
        std::vector<std::string> who;
        for (const auto& m : members) if (m.isRegisteredIn(e.getCourseCode())) who.push_back(m.getId());
        if (who.size() >= 2) {
            ++common;
            std::cout << "    " << std::left << std::setw(13) << e.getId() << std::setw(30)
                      << courseName(e.getCourseCode()).substr(0, 29);
            for (size_t i = 0; i < who.size(); ++i) std::cout << (i ? ", " : "") << who[i];
            std::cout << "\n";
        }
    }
    if (common == 0) std::cout << "    none\n";
    std::cout << "\n  Total distinct exams for the group: " << groupExams().size() << "\n";
}

void ExamSystem::generateGroupTimetable() {
    std::vector<Exam> ge = groupExams();
    std::vector<Student> gs = groupStudents();
    if (ge.empty()) { std::cout << "  The group members have no exams.\n"; return; }
    unsigned seed;
    Ordering o = askOrdering(seed);
    bool trace = askYesNo("Show the step-by-step colouring?");

    Scheduler sch;
    sch.build(ge, gs);
    ScheduleResult r = sch.schedule(o, seed, trace);
    if (trace) {
        header("STEP BY STEP - " + Scheduler::orderingName(o));
        for (size_t i = 0; i < r.trace.size(); ++i) std::cout << "  Step " << i + 1 << ": " << r.trace[i] << "\n";
    }
    applyGroupTimetable(ge, sch, r);

    printTimetable(ge, r.slots, sch);
    header("PERSONALISED TIMETABLE FOR EACH MEMBER");
    for (const auto& m : gs) printPersonalTimetable(m, ge, r.slots);
    std::cout << "\n  Saved to " << store_.folder() << "/group_timetable.json\n";
}

void ExamSystem::manageUniversitySchedule() {
    while (true) {
        header("UNIVERSITY'S ACTUAL EXAM SCHEDULE");
        auto& uni = group_.universitySchedule();
        if (uni.empty()) std::cout << "  (empty)\n";
        for (const auto& u : uni)
            std::cout << "  " << std::left << std::setw(10) << u.courseCode << std::setw(13) << u.date << u.time << "\n";
        std::cout << "\n1. Add / update an entry\n2. Delete an entry\n0. Back\n";
        int c = askInt("Choice: ", 0, 2);
        if (c == 0) return;
        std::string code = askId("Course code: ");
        auto it = std::find_if(uni.begin(), uni.end(), [&](const UniversityExam& u) { return u.courseCode == code; });
        if (c == 1) {
            std::string date = askRequired("Date (YYYY-MM-DD): ");
            int y, m, d;
            if (!SlotCalendar::parseDate(date, y, m, d)) { std::cout << "  Invalid date.\n"; continue; }
            std::string time = askRequired("Time (e.g. 08:00-10:00): ");
            if (it != uni.end()) { it->date = date; it->time = time; }
            else uni.push_back({code, date, time});
        } else if (it != uni.end()) {
            uni.erase(it);
        } else {
            std::cout << "  Not in the list.\n";
        }
        store_.saveGroup(group_);
    }
}

void ExamSystem::compareWithUniversity() {
    std::vector<Exam> ge = groupExams();
    std::vector<Student> gs = groupStudents();
    Scheduler sch;
    sch.build(ge, gs);

    if (groupSlots_.size() != ge.size()) {
        std::cout << "  No group timetable yet - generating one with Largest degree first.\n";
        ScheduleResult r = sch.schedule(Ordering::LargestDegreeFirst);
        applyGroupTimetable(ge, sch, r);
    }
    std::vector<int> ours;
    for (const auto& e : ge) ours.push_back(groupSlots_[e.getId()]);

    header("OUR TIMETABLE vs THE UNIVERSITY'S SCHEDULE");
    std::cout << "  " << std::left << std::setw(10) << "Course" << std::setw(16) << "Members" << std::setw(34)
              << "Our timetable" << "University\n  " << std::string(88, '-') << "\n";
    std::set<std::string> uniSlots, uniDays;
    int missing = 0;
    for (size_t i = 0; i < ge.size(); ++i) {
        std::string who;
        for (const auto& m : gs) if (m.isRegisteredIn(ge[i].getCourseCode())) who += (who.empty() ? "" : ",") + m.getId();
        const UniversityExam* u = group_.findUniversityExam(ge[i].getCourseCode());
        std::string ourText = "Day " + std::to_string(calendar_.dayIndex(ours[i]) + 1) + " " +
                              calendar_.weekdayOf(ours[i]) + " " + calendar_.timeOf(ours[i]) +
                              " (S" + std::to_string(ours[i] + 1) + ")";
        std::cout << "  " << std::setw(10) << ge[i].getCourseCode() << std::setw(16) << who << std::setw(34) << ourText;
        if (u) {
            std::cout << u->date << " " << u->time;
            uniSlots.insert(u->date + " " + u->time);
            uniDays.insert(u->date);
        } else {
            std::cout << "(not entered)";
            ++missing;
        }
        std::cout << "\n";
    }

    int ourSlots = Graph::countColors(ours);
    int ourDays = calendar_.dayIndex(ourSlots - 1) + 1;
    std::cout << "\n  Distinct time slots : ours " << ourSlots << "   university " << uniSlots.size() << "\n";
    std::cout << "  Exam days used      : ours " << ourDays << "   university " << uniDays.size() << "\n";
    if (missing) std::cout << "  (" << missing << " course(s) have no university entry yet - option 5)\n";

    // Per-member check of both schedules
    std::cout << "\n  Per member:\n";
    for (const auto& m : gs) {
        std::map<std::string, int> uniAt, uniDay;
        std::map<int, int> ourAt, ourDay;
        int uniClashes = 0, ourClashes = 0, uniHeavy = 0, ourHeavy = 0;
        for (size_t i = 0; i < ge.size(); ++i) {
            if (!m.isRegisteredIn(ge[i].getCourseCode())) continue;
            ourAt[ours[i]]++;
            ourDay[calendar_.dayIndex(ours[i])]++;
            if (const UniversityExam* u = group_.findUniversityExam(ge[i].getCourseCode())) {
                uniAt[u->date + " " + u->time]++;
                uniDay[u->date]++;
            }
        }
        for (const auto& kv : uniAt) if (kv.second > 1) uniClashes += kv.second - 1;
        for (const auto& kv : ourAt) if (kv.second > 1) ourClashes += kv.second - 1;
        for (const auto& kv : uniDay) if (kv.second > 1) ++uniHeavy;
        for (const auto& kv : ourDay) if (kv.second > 1) ++ourHeavy;
        std::cout << "    " << m.getId() << " " << std::setw(18) << m.getName().substr(0, 17)
                  << " clashes: ours " << ourClashes << ", university " << uniClashes
                  << " | days with 2+ exams: ours " << ourHeavy << ", university " << uniHeavy << "\n";
    }
    std::cout << "\n  Note: our timetable is as short as possible (fewest slots); the university spreads\n"
                 "  exams over more days because it schedules every student in the faculty, not only us.\n";
}
