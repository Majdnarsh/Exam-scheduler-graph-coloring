# Smart University Exam Scheduler — Graph Coloring in C++

A C++17 application that builds a university **final-exam timetable** with **no student clashes**. It models the problem as a graph and solves it with **greedy graph coloring**. It has a console menu and a full graphical interface (a local web page served by the C++ program).

---

## The idea: why graph coloring?

Scheduling exams has one hard rule: **a student can't sit two exams at the same time.** Graph coloring captures that rule exactly.

| Real problem | Graph model |
|---|---|
| An exam | A **vertex** (node) |
| Two exams share at least one student | An **edge** between those two vertices (a *conflict*) |
| A time slot (e.g. Mon 08:00–10:00) | A **color** |
| A clash-free timetable | A **valid coloring**: no edge joins two vertices of the same color |
| Using as few days as possible | Using the **fewest colors** |

So "find a timetable with no clashes and as few slots as possible" becomes "**color the conflict graph with as few colors as possible**." The smallest possible number of colors is the graph's *chromatic number*.

### Small example

```
Students:  Ali -> CENG300, MATH280      Sara -> CENG300, CENG310      Omar -> CENG310, MATH280

Conflict graph (edges = shared students):

        CENG300
        /     \
     Ali       Sara
      /           \
  MATH280 ---Omar--- CENG310

Every exam conflicts with the other two, so the graph is a triangle and needs 3 colors:
  CENG300 -> Slot 1    CENG310 -> Slot 2    MATH280 -> Slot 3
```

If a fourth exam, say ENGL201, were taken only by a student who has none of these courses, it would have no edges. It could then reuse **Slot 1**, sharing the slot with CENG300 without anyone having a clash.

---

## How the program uses it

1. **Build the conflict graph** (`Scheduler::build`, in `src/Scheduler.cpp`)
   Each exam becomes a vertex. For each student, the program connects every pair of exams that student must sit. It also records *which* students cause each conflict, so the program can explain it.

2. **Color the graph greedily** (`Graph::greedyColoring`, in `src/Graph.cpp`)
   The program visits the exams in a chosen order and gives each one the **smallest slot not already used by a conflicting exam**. With trace mode on, each step is explained, for example:
   `EX-CENG310 (CENG310): neighbours already use slot(s) {1} -> smallest free is Slot 2`

3. **Compare vertex orderings.** Greedy coloring is fast but not always optimal, because the result depends on the order you color in. The program lets you compare several orderings:
   - **Input order**: exams as entered
   - **Largest degree first (Welsh–Powell)**: the most-conflicted exams first
   - **Smallest degree first**: usually worse; included for comparison
   - **Most students first**: the biggest exams first
   - **Random order**: seeded shuffle
   - **DSatur**: always colors the exam whose neighbours already use the most different slots. This usually gives the best result.

4. **Check the answer**
   - `Graph::isValidColoring` confirms that no two conflicting exams share a slot.
   - `Graph::largestClique` uses the **Bron–Kerbosch** algorithm with pivoting to find the largest group of exams that all conflict with each other. A clique of size *k* needs at least *k* slots, so this is a **lower bound**. If the schedule uses exactly *k* slots, it is provably optimal.

5. **Turn colors into real dates** (`SlotCalendar`)
   Slot numbers are mapped to actual dates and times from `data/settings.json`, such as three sessions per day that skip Sundays.

---

## Features

- OOP design: `Student`, `Course`, `Exam`, `Graph`, `Scheduler`, `SlotCalendar`, `ExamSystem`
- STL throughout: `vector`, `set`, `map`, algorithms
- Data persisted as JSON in `data/*.json` (sample data included)
- Console menu **and** a web GUI (`http://127.0.0.1:8080`) whose back end is the C++ program
- Step-by-step explanation of every scheduling decision
- A "group timetable" mode that compares the generated schedule with the university's official dates

## Folder layout

```
src/              all .h / .cpp files
                  json.hpp  = nlohmann/json (MIT)    httplib.h = cpp-httplib (MIT)
data/             JSON data files (sample data)
gui/index.html    source of the graphical interface
gui/embed_gui.py  copies index.html into src/GuiTemplate.cpp (only needed if you edit the GUI)
CMakeLists.txt
```

## Build

**g++ (Linux / macOS):** `g++ -std=c++17 -O2 -pthread src/*.cpp -o ExamScheduler`

**MinGW (Windows):** `g++ -std=c++17 -O2 src/*.cpp -o ExamScheduler -lws2_32`

**CMake:** `mkdir build && cd build && cmake .. && cmake --build .`

**Visual Studio:** create an Empty C++ project, add every file in `src/`, and set *C/C++ > Language > C++ Language Standard* to **ISO C++17**. Then press Ctrl+F5.

## Run

- `ExamScheduler` opens the console menu. If `data/` is empty, it offers to load the sample data.
- Menu option **12**, or `ExamScheduler --gui`, starts the graphical interface and opens your browser.
- *Settings > Stop server* in the GUI returns you to the console menu.

## Third-party libraries

- [nlohmann/json](https://github.com/nlohmann/json) (MIT)
- [cpp-httplib](https://github.com/yhirose/cpp-httplib) (MIT)
