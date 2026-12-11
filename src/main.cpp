// main.cpp - Smart University Exam Scheduling System
// C++17 | OOP + STL + JSON (nlohmann/json) + Greedy Graph Colouring
//
// Usage:  ExamScheduler [data-folder] [--gui]
//   --gui   start the graphical interface straight away (instead of the console menu)
#include <string>
#include "ExamSystem.h"

int main(int argc, char* argv[]) {
    std::string folder = "data";
    bool gui = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--gui") gui = true;
        else folder = a;
    }
    ExamSystem app(folder);
    if (gui) app.runWebGui();
    app.run();
    return 0;
}
