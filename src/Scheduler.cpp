// Scheduler.cpp
#include "Scheduler.h"
#include <algorithm>
#include <numeric>
#include <random>

void Scheduler::build(const std::vector<Exam>& exams, const std::vector<Student>& students) {
    const int n = static_cast<int>(exams.size());
    examIds_.clear();
    courses_.clear();
    studentCount_.assign(n, 0);
    shared_.clear();
    graph_ = Graph(n);

    // course code -> list of exam vertices for that course
    std::map<std::string, std::vector<int>> examsOfCourse;
    for (int i = 0; i < n; ++i) {
        examIds_.push_back(exams[i].getId());
        courses_.push_back(exams[i].getCourseCode());
        examsOfCourse[exams[i].getCourseCode()].push_back(i);
    }

    for (const Student& s : students) {
        // All exams this student must sit
        std::vector<int> mine;
        for (const std::string& code : s.getCourses()) {
            auto it = examsOfCourse.find(code);
            if (it != examsOfCourse.end())
                mine.insert(mine.end(), it->second.begin(), it->second.end());
        }
        for (int v : mine) ++studentCount_[v];

        // Every pair of those exams is a conflict
        for (size_t a = 0; a < mine.size(); ++a)
            for (size_t b = a + 1; b < mine.size(); ++b) {
                int u = std::min(mine[a], mine[b]);
                int v = std::max(mine[a], mine[b]);
                if (u == v) continue;
                graph_.addEdge(u, v);
                shared_[{u, v}].push_back(s.getId());
            }
    }
}

int Scheduler::indexOf(const std::string& examId) const {
    for (int i = 0; i < examCount(); ++i)
        if (examIds_[i] == examId) return i;
    return -1;
}

std::vector<Conflict> Scheduler::conflicts() const {
    std::vector<Conflict> out;
    for (const auto& kv : shared_)
        out.push_back({kv.first.first, kv.first.second, kv.second});
    return out;
}

std::vector<int> Scheduler::makeOrder(Ordering ordering, unsigned seed) const {
    std::vector<int> order(examCount());
    std::iota(order.begin(), order.end(), 0);

    switch (ordering) {
    case Ordering::InputOrder:
        break;
    case Ordering::LargestDegreeFirst:
        std::stable_sort(order.begin(), order.end(),
                         [&](int a, int b) { return graph_.degree(a) > graph_.degree(b); });
        break;
    case Ordering::SmallestDegreeFirst:
        std::stable_sort(order.begin(), order.end(),
                         [&](int a, int b) { return graph_.degree(a) < graph_.degree(b); });
        break;
    case Ordering::MostStudentsFirst:
        std::stable_sort(order.begin(), order.end(),
                         [&](int a, int b) { return studentCount_[a] > studentCount_[b]; });
        break;
    case Ordering::Random: {
        std::mt19937 rng(seed);
        std::shuffle(order.begin(), order.end(), rng);
        break;
    }
    case Ordering::DSatur: {
        std::vector<int> visit;
        graph_.dsaturColoring(&visit);
        order = visit;
        break;
    }
    }
    return order;
}

ScheduleResult Scheduler::scheduleWithOrder(const std::vector<int>& order, bool withTrace) const {
    ScheduleResult r;
    r.ordering = Ordering::InputOrder;
    r.order = order;
    std::vector<std::string> names;
    for (int i = 0; i < examCount(); ++i) names.push_back(examIds_[i] + " (" + courses_[i] + ")");
    r.slots = graph_.greedyColoring(order, &names, withTrace ? &r.trace : nullptr);
    r.slotCount = Graph::countColors(r.slots);
    return r;
}

ScheduleResult Scheduler::schedule(Ordering ordering, unsigned seed, bool withTrace) const {
    // For DSatur, colouring greedily in the DSatur visit order gives exactly the DSatur result.
    ScheduleResult r = scheduleWithOrder(makeOrder(ordering, seed), withTrace);
    r.ordering = ordering;
    return r;
}

std::string Scheduler::orderingName(Ordering o) {
    switch (o) {
    case Ordering::InputOrder:          return "Input order (as entered)";
    case Ordering::LargestDegreeFirst:  return "Largest degree first (Welsh-Powell)";
    case Ordering::SmallestDegreeFirst: return "Smallest degree first";
    case Ordering::MostStudentsFirst:   return "Most students first";
    case Ordering::Random:              return "Random order";
    case Ordering::DSatur:              return "DSatur (saturation degree)";
    }
    return "?";
}
