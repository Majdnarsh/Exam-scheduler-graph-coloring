// Scheduler.h - builds the exam conflict graph and colours it.
//
//   1. build(): one vertex per exam; for every student, connect every pair of
//      exams that the student has to sit  ->  conflict edge.
//   2. schedule(): choose a vertex order, run greedy colouring, colour = slot.
#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>
#include "Exam.h"
#include "Graph.h"
#include "Student.h"

enum class Ordering {
    InputOrder = 1,        // exams in the order they were created
    LargestDegreeFirst,    // Welsh-Powell: most conflicts first
    SmallestDegreeFirst,   // fewest conflicts first (usually worse - good for comparison)
    MostStudentsFirst,     // biggest exams first
    Random,                // random shuffle (seeded)
    DSatur                 // dynamic order: most "saturated" exam next
};

struct Conflict {
    int examA;                          // vertex index
    int examB;
    std::vector<std::string> students;  // IDs of students who have both exams
};

struct ScheduleResult {
    Ordering ordering;
    std::vector<int> order;             // the order in which exams were coloured
    std::vector<int> slots;             // slots[i] = slot of exam i (0-based)
    int slotCount = 0;
    std::vector<std::string> trace;     // step-by-step explanation
};

class Scheduler {
public:
    // Builds the conflict graph for the given exams and students.
    void build(const std::vector<Exam>& exams, const std::vector<Student>& students);

    const Graph& graph() const { return graph_; }
    int examCount() const { return static_cast<int>(examIds_.size()); }
    const std::string& examId(int v) const { return examIds_[v]; }
    const std::string& courseOf(int v) const { return courses_[v]; }
    int studentCount(int v) const { return studentCount_[v]; }
    int indexOf(const std::string& examId) const;   // -1 if not found

    std::vector<Conflict> conflicts() const;
    std::vector<int> makeOrder(Ordering ordering, unsigned seed = 0) const;

    ScheduleResult schedule(Ordering ordering, unsigned seed = 0, bool withTrace = false) const;
    ScheduleResult scheduleWithOrder(const std::vector<int>& order, bool withTrace = false) const;

    static std::string orderingName(Ordering o);

private:
    std::vector<std::string> examIds_;
    std::vector<std::string> courses_;
    std::vector<int> studentCount_;
    std::map<std::pair<int, int>, std::vector<std::string>> shared_;   // (a<b) -> students
    Graph graph_;
};
