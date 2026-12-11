// WebApi.cpp - the JSON API behind the graphical interface.
//
// The browser page never changes data by itself. It sends a request such as
//     POST /api/students   {"id":"S300","name":"...","courses":["CENG300"]}
// and this file runs the real C++ classes (Student, Scheduler, Graph, ...),
// saves the JSON files, and answers with:
//     { "ok": true, "message": "...", "explain": ["what happened", ...], "state": {...} }
// "explain" is shown in the page's "What's happening" panel.
#include "ExamSystem.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "GuiTemplate.h"

using json = nlohmann::ordered_json;

// =====================================================================
//  Small helpers
// =====================================================================

static HttpResponse jsonResponse(const json& j, int status = 200) {
    HttpResponse r;
    r.status = status;
    r.body = j.dump();
    return r;
}

static HttpResponse fail(const std::string& message, int status = 400) {
    return jsonResponse({ {"ok", false}, {"error", message} }, status);
}

static std::string urlDecode(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            out += static_cast<char>(std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else if (s[i] == '+') {
            out += ' ';
        } else {
            out += s[i];
        }
    }
    return out;
}

static std::vector<std::string> splitPath(const std::string& path) {
    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string p;
    while (std::getline(ss, p, '/'))
        if (!p.empty()) parts.push_back(urlDecode(p));
    return parts;
}

static std::string upperId(std::string s) {
    s.erase(std::remove_if(s.begin(), s.end(), [](char c) { return c == ' ' || c == '\t'; }), s.end());
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

static std::string str(const json& j, const char* key, const std::string& def = "") {
    if (!j.contains(key) || j[key].is_null()) return def;
    if (j[key].is_string()) return j[key].get<std::string>();
    return j[key].dump();
}

static bool parseOrdering(const std::string& s, Ordering& o) {
    static const std::map<std::string, Ordering> m = {
        {"input", Ordering::InputOrder}, {"ldf", Ordering::LargestDegreeFirst},
        {"sdf", Ordering::SmallestDegreeFirst}, {"most", Ordering::MostStudentsFirst},
        {"random", Ordering::Random}, {"dsatur", Ordering::DSatur} };
    auto it = m.find(s);
    if (it == m.end()) return false;
    o = it->second;
    return true;
}

static std::string orderingIdea(Ordering o, unsigned seed) {
    switch (o) {
    case Ordering::InputOrder: return "Input order: exams are coloured in the order they were created.";
    case Ordering::LargestDegreeFirst: return "Welsh-Powell: the exams with the most conflicts are coloured first, while many slots are still free.";
    case Ordering::SmallestDegreeFirst: return "Smallest degree first: the exams with the fewest conflicts go first (usually worse, useful for comparison).";
    case Ordering::MostStudentsFirst: return "Most students first: the biggest exams are placed first.";
    case Ordering::Random: return "Random order (seed " + std::to_string(seed) + "): a shuffled order, to see how much the order matters.";
    case Ordering::DSatur: return "DSatur: the next exam is always the one whose neighbours already use the most different slots.";
    }
    return "";
}

// Builds the step list for the animation: for each exam in 'order', which slots its
// already-coloured neighbours used and which slot it got. 'toGlobal' maps local -> exams_ index.
static json traceJson(const Graph& g, const std::vector<int>& order, const std::vector<int>& slots,
                      const std::vector<int>& toGlobal) {
    json steps = json::array();
    std::vector<bool> done(g.size(), false);
    for (int v : order) {
        std::set<int> used;
        for (int u : g.neighbors(v))
            if (done[u] && slots[u] >= 0) used.insert(slots[u]);
        done[v] = true;
        steps.push_back({ {"v", toGlobal[v]}, {"used", std::vector<int>(used.begin(), used.end())}, {"c", slots[v]} });
    }
    return steps;
}

// =====================================================================
//  Start the server
// =====================================================================

void ExamSystem::runWebGui() {
    HttpServer server;
    int port = server.bind(8080);
    if (port < 0) {
        std::cout << "  [!] Could not start the local server (ports 8080-8089 are busy).\n";
        return;
    }
    std::string url = "http://127.0.0.1:" + std::to_string(port) + "/";
#if defined(_WIN32)
    std::string cmd = "start \"\" \"" + url + "\"";
#elif defined(__APPLE__)
    std::string cmd = "open \"" + url + "\"";
#else
    std::string cmd = "xdg-open \"" + url + "\" >/dev/null 2>&1 &";
#endif
    std::cout << "\n  ============================================================\n"
              << "   GUI running at  " << url << "\n"
              << "   Your browser should open by itself. If not, copy the address.\n"
              << "   Keep this window open while you use the GUI.\n"
              << "   To return to the menu: click 'Stop server' in the GUI (Settings page).\n"
              << "  ============================================================\n\n";
    if (std::system(cmd.c_str()) != 0) std::cout << "  (Open the address above in your browser.)\n";

    server_ = &server;
    server.run([this](const HttpRequest& req) { return handleRequest(req); });
    server_ = nullptr;
    std::cout << "  GUI stopped - back to the console menu.\n";
}

// =====================================================================
//  Router
// =====================================================================

HttpResponse ExamSystem::handleRequest(const HttpRequest& req) {
    std::vector<std::string> p = splitPath(req.path);

    // The page itself
    if (req.method == "GET" && (p.empty() || p[0] == "index.html")) {
        HttpResponse r;
        r.contentType = "text/html; charset=utf-8";
        for (int i = 0; i < GuiTemplate::kPartCount; ++i) r.body += GuiTemplate::kParts[i];
        return r;
    }
    if (p.empty() || p[0] != "api") return fail("Not found", 404);
    if (p.size() < 2) return fail("Not found", 404);

    json body = json::object();
    if (!req.body.empty()) {
        try { body = json::parse(req.body); }
        catch (...) { return fail("The request body is not valid JSON."); }
    }
    if (req.method != "GET") std::cout << "  [GUI] " << req.method << " " << req.path << "\n";

    const std::string& what = p[1];
    const std::string arg = p.size() > 2 ? p[2] : "";

    if (what == "state" && req.method == "GET") return jsonResponse({ {"ok", true}, {"state", stateJson()} });
    if (what == "students") return apiStudents(req.method, upperId(arg), body);
    if (what == "courses") return apiCourses(req.method, upperId(arg), body);
    if (what == "exams") return apiExams(req.method, upperId(arg), body);
    if (what == "registrations" && req.method == "POST") return apiRegistration(body);
    if (what == "schedule" && req.method == "POST") return apiSchedule(body, false);
    if (what == "experiment" && req.method == "POST") return apiExperiment(body);
    if (what == "settings" && req.method == "PUT") return apiSettings(body);
    if (what == "group") {
        if (arg == "members" && req.method == "PUT") return apiGroupMembers(body);
        if (arg == "university" && req.method == "PUT") return apiUniversity(body);
        if (arg == "schedule" && req.method == "POST") return apiSchedule(body, true);
    }
    if (what == "report" && req.method == "GET") {
        bool grp = arg == "group";
        std::vector<Exam> ex = grp ? groupExams() : exams_;
        if (grp)
            for (auto& e : ex) {
                auto it = groupSlots_.find(e.getId());
                e.setSlot(it == groupSlots_.end() ? -1 : it->second);
            }
        std::string text = buildConflictReport(ex, grp ? groupStudents() : students_,
                                               grp ? "CONFLICT REPORT - OUR GROUP" : "CONFLICT REPORT - ALL EXAMS");
        std::string file = grp ? "group_conflict_report.txt" : "conflict_report.txt";
        store_.writeText(file, text);
        return jsonResponse({ {"ok", true}, {"report", text}, {"file", store_.folder() + "/" + file} });
    }
    if (what == "reset" && req.method == "POST") {
        loadSampleData();
        return ok("Sample data loaded", { "All data was replaced by the sample data set (12 students, 12 courses, 12 exams).",
                                         "The old timetable was cleared. Generate a new one on the Timetable page." });
    }
    if (what == "stop" && req.method == "POST") {
        saveAll();
        if (server_) server_->stopSoon();
        return jsonResponse({ {"ok", true}, {"message", "Server stopped. You can close this tab."} });
    }
    return fail("Unknown request: " + req.method + " " + req.path, 404);
}

HttpResponse ExamSystem::ok(const std::string& message, const std::vector<std::string>& explain) {
    return jsonResponse({ {"ok", true}, {"message", message}, {"explain", explain}, {"state", stateJson()} });
}

// After any change: describe how the conflict graph and the current timetable were affected.
void ExamSystem::explainGraphChange(std::vector<std::string>& ex, int examsBefore, int edgesBefore) const {
    Scheduler sch;
    sch.build(exams_, students_);
    int edges = sch.graph().edgeCount();
    std::string delta = edges == edgesBefore ? "no change"
                      : (edges > edgesBefore ? "+" : "") + std::to_string(edges - edgesBefore);
    ex.push_back("Conflict graph rebuilt: " + std::to_string(sch.examCount()) + " exams (vertices), " +
                 std::to_string(edges) + " conflicts (edges), " + delta + ".");
    (void)examsBefore;

    bool any = false;
    int unscheduled = 0, clashes = 0;
    for (const auto& e : exams_) { any |= e.isScheduled(); if (!e.isScheduled()) ++unscheduled; }
    if (!any) return;
    for (const auto& c : sch.conflicts())
        if (exams_[c.examA].isScheduled() && exams_[c.examA].getSlot() == exams_[c.examB].getSlot()) ++clashes;
    if (clashes > 0)
        ex.push_back("The current timetable now has " + std::to_string(clashes) +
                     " clash(es): two conflicting exams share a slot. Generate the timetable again.");
    else if (unscheduled > 0)
        ex.push_back(std::to_string(unscheduled) + " exam(s) have no time slot yet. Generate the timetable again.");
    else
        ex.push_back("The current timetable is still valid (no student has two exams at once).");
}

// =====================================================================
//  State sent to the page
// =====================================================================

json ExamSystem::stateJson() const {
    Scheduler sch;
    sch.build(exams_, students_);
    const Graph& g = sch.graph();
    const int n = sch.examCount();
    json st;

    st["students"] = json::array();
    for (const auto& s : students_) {
        json j = s.toJson();
        j["inGroup"] = group_.isMember(s.getId());
        st["students"].push_back(j);
    }
    st["courses"] = json::array();
    for (const auto& c : courses_) {
        json j = c.toJson();
        j["students"] = std::count_if(students_.begin(), students_.end(),
                                      [&](const Student& s) { return s.isRegisteredIn(c.getCode()); });
        j["exams"] = std::count_if(exams_.begin(), exams_.end(),
                                   [&](const Exam& e) { return e.getCourseCode() == c.getCode(); });
        st["courses"].push_back(j);
    }
    st["exams"] = json::array();
    for (int i = 0; i < n; ++i) {
        json j = exams_[i].toJson();
        j["students"] = sch.studentCount(i);
        j["degree"] = g.degree(i);
        st["exams"].push_back(j);
    }

    json edges = json::array();
    for (const auto& c : sch.conflicts()) edges.push_back({ c.examA, c.examB, c.students });
    st["graph"] = { {"edges", edges}, {"clique", g.largestClique()} };

    // ----- current timetable -----
    std::vector<int> slots(n);
    int scheduled = 0, slotsUsed = 0;
    for (int i = 0; i < n; ++i) {
        slots[i] = exams_[i].getSlot();
        if (slots[i] >= 0) { ++scheduled; slotsUsed = std::max(slotsUsed, slots[i] + 1); }
    }
    json clashes = json::array();
    for (const auto& c : sch.conflicts())
        if (slots[c.examA] >= 0 && slots[c.examA] == slots[c.examB]) clashes.push_back({ c.examA, c.examB });

    std::vector<int> order;
    std::set<int> seen;
    for (const auto& id : lastOrderIds_) {
        int v = sch.indexOf(id);
        if (v >= 0 && slots[v] >= 0 && seen.insert(v).second) order.push_back(v);
    }
    if (static_cast<int>(order.size()) != scheduled) {      // fall back: by slot
        order.clear();
        for (int i = 0; i < n; ++i) if (slots[i] >= 0) order.push_back(i);
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return slots[a] < slots[b]; });
    }
    std::vector<int> identity(n);
    for (int i = 0; i < n; ++i) identity[i] = i;
    st["timetable"] = { {"ordering", lastOrdering_}, {"scheduled", scheduled}, {"total", n},
                        {"slotsUsed", slotsUsed},
                        {"days", slotsUsed ? calendar_.dayIndex(slotsUsed - 1) + 1 : 0},
                        {"complete", scheduled == n && n > 0}, {"clashes", clashes},
                        {"valid", scheduled == n && n > 0 && clashes.empty()},
                        {"trace", traceJson(g, order, slots, identity)} };

    json settings = calendar_.toJson();
    settings["slotsPerDay"] = calendar_.getSlotsPerDay();
    st["settings"] = settings;

    st["group"] = groupJson();

    // Calendar labels for every slot the page may need to draw
    int maxSlots = std::max(slotsUsed, st["group"].value("slotsUsed", 0));
    int days = maxSlots ? calendar_.dayIndex(maxSlots - 1) + 1 : 0;
    json info = json::array();
    for (int s = 0; s < days * calendar_.getSlotsPerDay(); ++s)
        info.push_back({ {"day", calendar_.dayIndex(s)}, {"weekday", calendar_.weekdayOf(s)},
                         {"date", calendar_.dateOf(s)}, {"time", calendar_.timeOf(s)} });
    st["slotInfo"] = info;
    st["dataFolder"] = store_.folder();
    return st;
}

json ExamSystem::groupJson() const {
    json gj;
    gj["members"] = group_.getMembers();
    json uni = json::array();
    for (const auto& u : group_.universitySchedule()) uni.push_back(u.toJson());
    gj["universitySchedule"] = uni;

    std::vector<Student> gs = groupStudents();
    bool ready = gs.size() == static_cast<size_t>(Group::kMembers);
    gj["ready"] = ready;
    gj["slotsUsed"] = 0;
    gj["timetable"] = nullptr;
    if (gs.empty()) return gj;

    std::vector<Exam> ge = groupExams();
    std::vector<int> toGlobal;
    for (const auto& e : ge)
        for (int i = 0; i < static_cast<int>(exams_.size()); ++i)
            if (exams_[i].getId() == e.getId()) toGlobal.push_back(i);
    gj["exams"] = toGlobal;

    Scheduler sch;
    sch.build(ge, gs);
    json edges = json::array();
    for (const auto& c : sch.conflicts()) edges.push_back({ toGlobal[c.examA], toGlobal[c.examB], c.students });
    gj["edges"] = edges;
    std::vector<int> clique;
    for (int v : sch.graph().largestClique()) clique.push_back(toGlobal[v]);
    gj["clique"] = clique;

    // Group timetable (only if every group exam has a slot)
    std::vector<int> slots;
    for (const auto& e : ge) {
        auto it = groupSlots_.find(e.getId());
        if (it == groupSlots_.end()) return gj;
        slots.push_back(it->second);
    }
    std::vector<int> order;
    std::set<int> seen;
    for (const auto& id : groupOrderIds_) {
        int v = sch.indexOf(id);
        if (v >= 0 && seen.insert(v).second) order.push_back(v);
    }
    if (order.size() != ge.size()) {
        order.clear();
        for (int i = 0; i < static_cast<int>(ge.size()); ++i) order.push_back(i);
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return slots[a] < slots[b]; });
    }
    int used = Graph::countColors(slots);
    json sl = json::object();
    for (size_t i = 0; i < ge.size(); ++i) sl[std::to_string(toGlobal[i])] = slots[i];
    gj["slotsUsed"] = used;
    gj["timetable"] = { {"ordering", groupOrdering_}, {"slots", sl}, {"slotsUsed", used},
                        {"days", calendar_.dayIndex(used - 1) + 1},
                        {"valid", sch.graph().isValidColoring(slots)},
                        {"trace", traceJson(sch.graph(), order, slots, toGlobal)} };

    // Comparison with the university's schedule
    std::set<std::string> uniSlots, uniDays;
    int missing = 0;
    for (const auto& e : ge) {
        const UniversityExam* u = group_.findUniversityExam(e.getCourseCode());
        if (u) { uniSlots.insert(u->date + " " + u->time); uniDays.insert(u->date); }
        else ++missing;
    }
    json members = json::array();
    for (const auto& m : gs) {
        std::map<std::string, int> uniAt, uniDay;
        std::map<int, int> ourAt, ourDay;
        for (size_t i = 0; i < ge.size(); ++i) {
            if (!m.isRegisteredIn(ge[i].getCourseCode())) continue;
            ourAt[slots[i]]++;
            ourDay[calendar_.dayIndex(slots[i])]++;
            if (const UniversityExam* u = group_.findUniversityExam(ge[i].getCourseCode())) {
                uniAt[u->date + " " + u->time]++;
                uniDay[u->date]++;
            }
        }
        int oc = 0, uc = 0, oh = 0, uh = 0;
        for (const auto& kv : ourAt) if (kv.second > 1) oc += kv.second - 1;
        for (const auto& kv : uniAt) if (kv.second > 1) uc += kv.second - 1;
        for (const auto& kv : ourDay) if (kv.second > 1) ++oh;
        for (const auto& kv : uniDay) if (kv.second > 1) ++uh;
        members.push_back({ {"id", m.getId()}, {"ourClashes", oc}, {"uniClashes", uc},
                            {"ourHeavyDays", oh}, {"uniHeavyDays", uh} });
    }
    gj["comparison"] = { {"ourSlots", used}, {"ourDays", calendar_.dayIndex(used - 1) + 1},
                         {"uniSlots", uniSlots.size()}, {"uniDays", uniDays.size()},
                         {"missing", missing}, {"members", members} };
    return gj;
}

// =====================================================================
//  Students
// =====================================================================

HttpResponse ExamSystem::apiStudents(const std::string& method, const std::string& id, const json& body) {
    Scheduler before;
    before.build(exams_, students_);
    int e0 = before.examCount(), g0 = before.graph().edgeCount();
    std::vector<std::string> ex;

    auto readCourses = [&](std::vector<std::string>& valid) {
        if (!body.contains("courses") || !body["courses"].is_array()) return;
        for (const auto& c : body["courses"]) {
            std::string code = upperId(c.get<std::string>());
            if (findCourse(code)) valid.push_back(code);
            else ex.push_back("Skipped unknown course " + code + ".");
        }
    };

    if (method == "POST") {
        std::string newId = upperId(str(body, "id"));
        std::string name = str(body, "name");
        if (newId.empty()) return fail("Student ID is required.");
        if (name.empty()) return fail("Name is required.");
        if (findStudent(newId)) return fail("A student with ID " + newId + " already exists.");
        Student s(newId, name, str(body, "major"));
        std::vector<std::string> courses;
        readCourses(courses);
        for (const auto& c : courses) s.registerCourse(c);
        students_.push_back(s);
        store_.saveStudents(students_);
        ex.insert(ex.begin(), "Created Student object " + newId + " and added it to the students vector.");
        ex.push_back("Registered in " + std::to_string(courses.size()) + " course(s). Every pair of their exams becomes a conflict edge.");
        explainGraphChange(ex, e0, g0);
        ex.push_back("Saved to students.json.");
        return ok("Student " + newId + " added", ex);
    }

    Student* s = findStudent(id);
    if (!s) return fail("Student " + id + " not found.", 404);

    if (method == "PUT") {
        std::string name = str(body, "name", s->getName());
        if (name.empty()) return fail("Name is required.");
        s->setName(name);
        s->setMajor(str(body, "major", s->getMajor()));
        if (body.contains("courses")) {
            std::vector<std::string> courses;
            readCourses(courses);
            std::vector<std::string> old = s->getCourses();
            int added = 0, dropped = 0;
            for (const auto& c : old)
                if (std::find(courses.begin(), courses.end(), c) == courses.end()) { s->dropCourse(c); ++dropped; }
            for (const auto& c : courses)
                if (s->registerCourse(c)) ++added;
            ex.push_back("Updated " + id + ": " + std::to_string(added) + " registration(s) added, " +
                         std::to_string(dropped) + " dropped.");
        } else {
            ex.push_back("Updated the name/major of " + id + ".");
        }
        store_.saveStudents(students_);
        explainGraphChange(ex, e0, g0);
        ex.push_back("Saved to students.json.");
        return ok("Student " + id + " updated", ex);
    }

    if (method == "DELETE") {
        std::string name = s->getName();
        students_.erase(std::remove_if(students_.begin(), students_.end(),
                                       [&](const Student& x) { return x.getId() == id; }), students_.end());
        ex.push_back("Removed " + id + " (" + name + ") and all their registrations.");
        if (group_.isMember(id)) {
            std::vector<std::string> m = group_.getMembers();
            m.erase(std::remove(m.begin(), m.end(), id), m.end());
            group_.setMembers(m);
            groupSlots_.clear();
            store_.saveGroup(group_);
            ex.push_back(id + " was a group member, so they were removed from the group too.");
        }
        store_.saveStudents(students_);
        explainGraphChange(ex, e0, g0);
        ex.push_back("Saved to students.json.");
        return ok("Student " + id + " deleted", ex);
    }
    return fail("Unsupported method.", 405);
}

// =====================================================================
//  Courses
// =====================================================================

HttpResponse ExamSystem::apiCourses(const std::string& method, const std::string& code, const json& body) {
    Scheduler before;
    before.build(exams_, students_);
    int e0 = before.examCount(), g0 = before.graph().edgeCount();
    std::vector<std::string> ex;

    auto readCredits = [&](int def, int& out) -> bool {
        if (!body.contains("credits")) { out = def; return true; }
        try { out = body["credits"].is_number() ? body["credits"].get<int>() : std::stoi(body["credits"].get<std::string>()); }
        catch (...) { return false; }
        return out >= 1 && out <= 6;
    };

    if (method == "POST") {
        std::string newCode = upperId(str(body, "code"));
        std::string name = str(body, "name");
        int credits;
        if (newCode.empty()) return fail("Course code is required.");
        if (name.empty()) return fail("Course name is required.");
        if (findCourse(newCode)) return fail("Course " + newCode + " already exists.");
        if (!readCredits(3, credits)) return fail("Credits must be a number from 1 to 6.");
        courses_.emplace_back(newCode, name, credits, str(body, "instructor"));
        store_.saveCourses(courses_);
        ex.push_back("Created Course " + newCode + " and saved courses.json.");
        if (body.value("createExam", true)) {
            std::string id = "EX-" + newCode;
            if (findExam(id)) id += "-2";
            exams_.emplace_back(id, newCode, credits <= 2 ? 90 : 120, "Final");
            store_.saveExams(exams_);
            ex.push_back("Created its final exam " + id + ": a new vertex in the conflict graph (no slot yet).");
        }
        explainGraphChange(ex, e0, g0);
        return ok("Course " + newCode + " added", ex);
    }

    Course* c = findCourse(code);
    if (!c) return fail("Course " + code + " not found.", 404);

    if (method == "PUT") {
        int credits;
        if (!readCredits(c->getCredits(), credits)) return fail("Credits must be a number from 1 to 6.");
        std::string name = str(body, "name", c->getName());
        if (name.empty()) return fail("Course name is required.");
        c->setName(name);
        c->setCredits(credits);
        c->setInstructor(str(body, "instructor", c->getInstructor()));
        store_.saveCourses(courses_);
        return ok("Course " + code + " updated", { "Updated course " + code + " and saved courses.json.",
                                                   "Name, credits and instructor do not affect conflicts, so the timetable is unchanged." });
    }

    if (method == "DELETE") {
        int regs = 0, exs = 0;
        for (auto& s : students_) if (s.dropCourse(code)) ++regs;
        auto old = exams_.size();
        exams_.erase(std::remove_if(exams_.begin(), exams_.end(),
                                    [&](const Exam& e) { return e.getCourseCode() == code; }), exams_.end());
        exs = static_cast<int>(old - exams_.size());
        courses_.erase(std::remove_if(courses_.begin(), courses_.end(),
                                      [&](const Course& x) { return x.getCode() == code; }), courses_.end());
        auto& uni = group_.universitySchedule();
        uni.erase(std::remove_if(uni.begin(), uni.end(), [&](const UniversityExam& u) { return u.courseCode == code; }), uni.end());
        saveAll();
        ex.push_back("Deleted course " + code + ".");
        ex.push_back("Cascade: removed " + std::to_string(exs) + " exam(s) and " + std::to_string(regs) +
                     " student registration(s), so no record points to a missing course.");
        explainGraphChange(ex, e0, g0);
        ex.push_back("Saved all JSON files.");
        return ok("Course " + code + " deleted", ex);
    }
    return fail("Unsupported method.", 405);
}

HttpResponse ExamSystem::apiRegistration(const json& body) {
    Scheduler before;
    before.build(exams_, students_);
    int e0 = before.examCount(), g0 = before.graph().edgeCount();
    std::string sid = upperId(str(body, "studentId")), code = upperId(str(body, "courseCode"));
    std::string action = str(body, "action", "add");
    Student* s = findStudent(sid);
    if (!s) return fail("Student " + sid + " not found.");
    if (!findCourse(code)) return fail("Course " + code + " not found.");
    std::vector<std::string> ex;
    if (action == "drop") {
        if (!s->dropCourse(code)) return fail(sid + " is not registered in " + code + ".");
        ex.push_back("Dropped " + sid + " from " + code + ".");
    } else {
        if (!s->registerCourse(code)) return fail(sid + " is already registered in " + code + ".");
        ex.push_back("Registered " + sid + " in " + code + ". Their other exams now conflict with " + code + "'s exam.");
    }
    store_.saveStudents(students_);
    explainGraphChange(ex, e0, g0);
    ex.push_back("Saved to students.json.");
    return ok(action == "drop" ? "Registration removed" : "Student registered", ex);
}

// =====================================================================
//  Exams
// =====================================================================

HttpResponse ExamSystem::apiExams(const std::string& method, const std::string& id, const json& body) {
    Scheduler before;
    before.build(exams_, students_);
    int e0 = before.examCount(), g0 = before.graph().edgeCount();
    std::vector<std::string> ex;

    auto readInt = [&](const char* key, int def, int lo, int hi, int& out) -> bool {
        if (!body.contains(key) || body[key].is_null() || (body[key].is_string() && body[key].get<std::string>().empty())) { out = def; return true; }
        try { out = body[key].is_number() ? body[key].get<int>() : std::stoi(body[key].get<std::string>()); }
        catch (...) { return false; }
        return out >= lo && out <= hi;
    };

    if (method == "POST") {
        std::string code = upperId(str(body, "courseCode"));
        if (!findCourse(code)) return fail("Choose an existing course.");
        std::string newId = upperId(str(body, "id"));
        if (newId.empty()) newId = "EX-" + code;
        if (findExam(newId)) return fail("Exam ID " + newId + " is already used.");
        int dur;
        if (!readInt("duration", 120, 30, 240, dur)) return fail("Duration must be 30 to 240 minutes.");
        std::string type = str(body, "type", "Final");
        exams_.emplace_back(newId, code, dur, type.empty() ? "Final" : type);
        store_.saveExams(exams_);
        ex.push_back("Created Exam " + newId + " for " + code + ": a new vertex in the conflict graph.");
        explainGraphChange(ex, e0, g0);
        ex.push_back("Saved to exams.json.");
        return ok("Exam " + newId + " created", ex);
    }

    Exam* e = findExam(id);
    if (!e) return fail("Exam " + id + " not found.", 404);

    if (method == "PUT") {
        std::string code = upperId(str(body, "courseCode", e->getCourseCode()));
        if (!findCourse(code)) return fail("Choose an existing course.");
        int dur, slot;
        if (!readInt("duration", e->getDuration(), 30, 240, dur)) return fail("Duration must be 30 to 240 minutes.");
        if (!readInt("slot", e->getSlot() + 1, 0, 1000, slot)) return fail("Slot must be 0 (none) or a positive number.");
        e->setCourseCode(code);
        e->setDuration(dur);
        e->setType(str(body, "type", e->getType()));
        bool slotChanged = slot - 1 != e->getSlot();
        e->setSlot(slot - 1);
        store_.saveExams(exams_);
        ex.push_back("Updated exam " + id + ".");
        if (slotChanged) ex.push_back(slot > 0 ? "Manually moved it to slot " + std::to_string(slot) + "." : "Removed its slot.");
        explainGraphChange(ex, e0, g0);
        ex.push_back("Saved to exams.json.");
        return ok("Exam " + id + " updated", ex);
    }

    if (method == "DELETE") {
        exams_.erase(std::remove_if(exams_.begin(), exams_.end(), [&](const Exam& x) { return x.getId() == id; }), exams_.end());
        store_.saveExams(exams_);
        ex.push_back("Deleted exam " + id + ": its vertex and all its edges are gone.");
        explainGraphChange(ex, e0, g0);
        ex.push_back("Saved to exams.json.");
        return ok("Exam " + id + " deleted", ex);
    }
    return fail("Unsupported method.", 405);
}

// =====================================================================
//  Scheduling (greedy graph colouring) - all exams or the group
// =====================================================================

HttpResponse ExamSystem::apiSchedule(const json& body, bool group) {
    Ordering o;
    if (!parseOrdering(str(body, "ordering", "ldf"), o)) return fail("Unknown ordering.");
    unsigned seed = static_cast<unsigned>(body.value("seed", 1));

    std::vector<Exam> ex = group ? groupExams() : exams_;
    std::vector<Student> st = group ? groupStudents() : students_;
    if (group && st.size() != static_cast<size_t>(Group::kMembers)) return fail("Set the 3 group members first.");
    if (ex.empty()) return fail("There are no exams to schedule.");

    Scheduler sch;
    sch.build(ex, st);
    ScheduleResult r = sch.schedule(o, seed);
    std::vector<int> clique = sch.graph().largestClique();
    int days = calendar_.dayIndex(r.slotCount - 1) + 1;

    std::vector<std::string> out;
    out.push_back("Built the conflict graph" + std::string(group ? " for our 3 members" : "") + ": " +
                  std::to_string(sch.examCount()) + " exams, " + std::to_string(sch.graph().edgeCount()) + " conflicts.");
    out.push_back(orderingIdea(o, seed));
    std::string first = "Colouring order: ";
    for (size_t i = 0; i < r.order.size() && i < 5; ++i)
        first += (i ? ", " : "") + ex[r.order[i]].getCourseCode() + " (" + std::to_string(sch.graph().degree(r.order[i])) + ")";
    out.push_back(first + (r.order.size() > 5 ? ", ..." : "") + "  - numbers are conflicts.");
    out.push_back("Each exam got the smallest slot not used by an already-coloured neighbour.");
    out.push_back("Result: " + std::to_string(r.slotCount) + " time slots over " + std::to_string(days) + " day(s)" +
                  (sch.graph().isValidColoring(r.slots) ? ", no clashes." : " - INVALID."));
    out.push_back(std::to_string(clique.size()) + " exams all conflict with each other (largest clique), so at least " +
                  std::to_string(clique.size()) + " slots are needed. " +
                  (static_cast<int>(clique.size()) == r.slotCount ? "This timetable is optimal."
                                                                  : "Another ordering might save a slot."));
    if (group) {
        applyGroupTimetable(ex, sch, r);
        out.push_back("Saved to group_timetable.json.");
    } else {
        applyTimetable(sch, r);
        out.push_back("Saved slots to exams.json and the timetable to timetable.json.");
    }
    return ok((group ? "Group timetable: " : "Timetable: ") + std::to_string(r.slotCount) + " slots", out);
}

HttpResponse ExamSystem::apiExperiment(const json& body) {
    bool group = str(body, "scope", "all") == "group";
    int trials = std::max(0, std::min(10000, body.value("trials", 500)));
    std::vector<Exam> ex = group ? groupExams() : exams_;
    std::vector<Student> st = group ? groupStudents() : students_;
    if (ex.empty()) return fail("There are no exams to test.");

    Scheduler sch;
    sch.build(ex, st);
    json results = json::array();
    const char* ids[] = {"input", "ldf", "sdf", "most", "dsatur"};
    for (const char* id : ids) {
        Ordering o;
        parseOrdering(id, o);
        ScheduleResult r = sch.schedule(o);
        json first = json::array();
        for (size_t i = 0; i < r.order.size() && i < 6; ++i) first.push_back(ex[r.order[i]].getCourseCode());
        results.push_back({ {"id", id}, {"name", Scheduler::orderingName(o)}, {"slots", r.slotCount}, {"first", first} });
    }
    std::map<int, int> hist;
    int best = 1 << 30, worst = 0;
    double sum = 0;
    for (int t = 0; t < trials; ++t) {
        int c = sch.schedule(Ordering::Random, static_cast<unsigned>(t)).slotCount;
        hist[c]++;
        sum += c;
        best = std::min(best, c);
        worst = std::max(worst, c);
    }
    json h = json::array();
    for (const auto& kv : hist) h.push_back({ {"slots", kv.first}, {"count", kv.second} });
    int clique = static_cast<int>(sch.graph().largestClique().size());
    std::ostringstream avg;
    avg.precision(3);
    avg << (trials ? sum / trials : 0);

    json res = { {"ok", true}, {"message", "Ordering test finished"},
                 {"results", results}, {"clique", clique},
                 {"random", { {"trials", trials}, {"best", trials ? best : 0}, {"worst", worst},
                              {"average", trials ? sum / trials : 0}, {"histogram", h} }},
                 {"explain", { "Ran the C++ greedy colouring with 5 fixed orderings and " + std::to_string(trials) + " random orders on " +
                               std::to_string(sch.examCount()) + " exams.",
                               "Random orders needed between " + std::to_string(best) + " and " + std::to_string(worst) +
                               " slots (average " + avg.str() + ").",
                               "Lower bound from the largest clique: " + std::to_string(clique) + " slots." }} };
    return jsonResponse(res);
}

// =====================================================================
//  Settings and group
// =====================================================================

HttpResponse ExamSystem::apiSettings(const json& body) {
    std::vector<std::string> ex;
    if (body.contains("startDate")) {
        if (!calendar_.setStartDate(str(body, "startDate"))) return fail("Invalid start date (use YYYY-MM-DD).");
    }
    if (body.contains("times")) {
        std::vector<std::string> times;
        for (const auto& t : body["times"]) {
            std::string s = t.get<std::string>();
            if (!s.empty()) times.push_back(s);
        }
        if (times.empty() || times.size() > 6) return fail("Give between 1 and 6 time slots per day.");
        calendar_.setTimes(times);
    }
    if (body.contains("skipSundays")) calendar_.setSkipSundays(body["skipSundays"].get<bool>());
    store_.saveSettings(calendar_);
    ex.push_back("Saved settings.json: first day " + calendar_.getStartDate() + ", " +
                 std::to_string(calendar_.getSlotsPerDay()) + " slots per day" +
                 (calendar_.getSkipSundays() ? ", Sundays skipped." : "."));
    ex.push_back("Slot numbers do not change; only the dates and times shown for each slot do.");
    return ok("Settings saved", ex);
}

HttpResponse ExamSystem::apiGroupMembers(const json& body) {
    if (!body.contains("members") || !body["members"].is_array()) return fail("Send 3 student IDs.");
    std::vector<std::string> ids;
    for (const auto& m : body["members"]) {
        std::string id = upperId(m.get<std::string>());
        if (!findStudent(id)) return fail("Student " + id + " not found.");
        if (std::find(ids.begin(), ids.end(), id) != ids.end()) return fail("Each member must be different.");
        ids.push_back(id);
    }
    if (ids.size() != static_cast<size_t>(Group::kMembers)) return fail("Choose exactly 3 members.");
    group_.setMembers(ids);
    groupSlots_.clear();
    groupOrderIds_.clear();
    store_.saveGroup(group_);
    return ok("Group saved", { "Group members set to " + ids[0] + ", " + ids[1] + ", " + ids[2] + " and saved to group.json.",
                               "Generate the group timetable to schedule only their exams." });
}

HttpResponse ExamSystem::apiUniversity(const json& body) {
    if (!body.contains("entries") || !body["entries"].is_array()) return fail("Send a list of entries.");
    std::vector<UniversityExam> list;
    std::set<std::string> seen;
    for (const auto& e : body["entries"]) {
        UniversityExam u{ upperId(str(e, "courseCode")), str(e, "date"), str(e, "time") };
        int y, m, d;
        if (u.courseCode.empty()) continue;
        if (!findCourse(u.courseCode)) return fail("Unknown course " + u.courseCode + ".");
        if (!SlotCalendar::parseDate(u.date, y, m, d)) return fail("Invalid date for " + u.courseCode + " (use YYYY-MM-DD).");
        if (u.time.empty()) return fail("Time is missing for " + u.courseCode + ".");
        if (!seen.insert(u.courseCode).second) return fail(u.courseCode + " appears twice.");
        list.push_back(u);
    }
    group_.universitySchedule() = list;
    store_.saveGroup(group_);
    return ok("University schedule saved", { "Saved " + std::to_string(list.size()) + " university exam date(s) to group.json.",
                                             "The comparison on the Our group page now uses these dates." });
}
