// SampleData.h - a ready-made data set so the program can be demonstrated
// immediately. Replace the three group members' courses with your real ones.
#pragma once

#include <vector>
#include "Course.h"
#include "Exam.h"
#include "Group.h"
#include "Student.h"

namespace SampleData {
void fill(std::vector<Student>& students, std::vector<Course>& courses,
          std::vector<Exam>& exams, Group& group);
}
