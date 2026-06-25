#ifndef GRADES_H
#define GRADES_H

#include "filehandler.h"
#include "student_ops.h"
#include "attendance.h"

// -------------------------------------------------------------------------
// grades.txt column indices
// Header: roll, course_code, semester, weighted_total, letter_grade
// -------------------------------------------------------------------------
const int GRD_COL_ROLL    = 0;
const int GRD_COL_COURSE  = 1;
const int GRD_COL_SEM     = 2;
const int GRD_COL_TOTAL   = 3;
const int GRD_COL_GRADE   = 4;

// -------------------------------------------------------------------------
// MarksEntry: raw marks for one student in one course.
// Computed fields (weightedTotal, letterGrade) filled by computeWeightedTotal
// and getLetterGrade.
// -------------------------------------------------------------------------
struct MarksEntry {
    char   roll[MAX_FIELD_LEN];
    char   courseCode[MAX_FIELD_LEN];
    char   semester[MAX_FIELD_LEN];

    // Raw inputs
    double quizMarks[5];   // up to 5 quizzes; unused slots = 0
    int    quizCount;      // how many quizzes were entered (1-5)
    double assignments[5]; // up to 5 assignments
    int    asgCount;
    double midMarks;       // out of 40
    double finalMarks;     // out of 60

    // Computed
    double quizAvg;        // bestThreeOfFive result
    double asgnAvg;        // simple average of assignments
    double weightedTotal;  // quiz*0.10 + asgn*0.10 + mid*0.30 + final*0.50
    char   letterGrade[4]; // "A", "B+", "B", "C+", "C", "D", "F"
};

// -------------------------------------------------------------------------
// Stats: class statistics for one course in one semester
// -------------------------------------------------------------------------
struct Stats {
    double highest;
    double lowest;
    double mean;
    double median;   // computed after sorting a local copy — manual sort
    int    count;
};

// =========================================================================
// Public API
// =========================================================================

// Interactively enter marks for a student in a course.
// Validates all ranges, calls bestThreeOfFive, computeWeightedTotal,
// getLetterGrade, applyAttendancePenalty, then saves to grades.txt.
void enterMarks(const char* roll, const char* courseCode,
                const char* semester);

// Find best 3 of up to 5 quiz scores WITHOUT sorting (manual loop).
// Excludes the two lowest. Handles n < 3 edge case.
// Returns the average of the best three (or all if n < 3).
double bestThreeOfFive(const double* marks, int n);

// Weighted formula: quiz*0.10 + asgn*0.10 + mid*0.30 + final*0.50
// All inputs are already scaled to 100.
double computeWeightedTotal(double quizAvg, double asgnAvg,
                             double mid, double final_);

// Map numeric total to letter grade string.
// >=85 A | >=80 B+ | >=70 B | >=65 C+ | >=60 C | >=50 D | else F
const char* getLetterGrade(double total);

// Compute credit-weighted GPA for all courses in a semester.
// GPA points: A=4.0, B+=3.5, B=3.0, C+=2.5, C=2.0, D=1.0, F=0.0
// Manual loop — no algorithm library.
double computeGPA(const char* roll, const char* semester,
                  const Table* grades, const Table* enrollments,
                  const Table* courses);

// Return class Stats (highest, lowest, mean, median) for a course+semester.
// Median is found by sorting a local copy with bubble sort (no STL).
Stats computeClassStats(const char* courseCode, const char* semester,
                        const Table* grades);

// If attendance < 75%, override letter grade to "F" in grades.txt.
// Calls getAttendancePct from attendance module.
void applyAttendancePenalty(const char* roll, const char* courseCode,
                             const char* semester);

// Print a formatted grade sheet for one student across all courses.
void printStudentGrades(const char* roll, const char* semester,
                        const Table* grades, const Table* courses);

// Print class statistics table.
void printClassStats(const char* courseCode, const char* semester,
                     const Table* grades);

// Convert letter grade to GPA points.
double gradeToPoints(const char* grade);

#endif // GRADES_H
