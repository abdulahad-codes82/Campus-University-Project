#ifndef REPORTS_H
#define REPORTS_H

#include "filehandler.h"
#include "student_ops.h"
#include "grades.h"
#include "attendance.h"
#include "fee_tracker.h"

// =========================================================================
// M7 — reports.h / reports.cpp
// All formatted report generators. Calls grades, attendance, fee_tracker.
// No STL, no <algorithm>, no <ctime>. All sorting is manual.
// exportReportToFile() redirects cout to ofstream and restores after.
// =========================================================================

// -------------------------------------------------------------------------
// DeptSummary: used by printDepartmentSummary
// Parallel arrays for grouping — no map/set.
// -------------------------------------------------------------------------
const int MAX_DEPTS = 20;
struct DeptSummary {
    char   names[MAX_DEPTS][MAX_FIELD_LEN];  // department name
    int    count[MAX_DEPTS];                 // number of students
    double cgpaSum[MAX_DEPTS];               // sum of CGPA values
    int    passCount[MAX_DEPTS];             // students with CGPA >= 2.0
    int    deptCount;                        // how many unique depts found
};

// -------------------------------------------------------------------------
// ReportType: used by exportReportToFile to know which report to run
// -------------------------------------------------------------------------
enum ReportType {
    REPORT_MERIT_LIST         = 1,
    REPORT_ATTENDANCE_DEFAULT = 2,
    REPORT_FEE_DEFAULT        = 3,
    REPORT_SEMESTER_RESULT    = 4,
    REPORT_DEPT_SUMMARY       = 5
};

// =========================================================================
// Public API
// =========================================================================

// All active students sorted by CGPA descending (selection sort).
// Formatted table with rank column.
void printMeritList();

// Students with any course attendance < 75%.
// Shows roll, name, course, and percentage.
void printAttendanceDefaulters();

// All fee defaulters formatted with outstanding amount and weeks overdue.
// Calls getDefaulters() from fee_tracker.
void printFeeDefaulters(const char* todayDate);

// Full result sheet with borders: grade, GPA, attendance status per student
// for a given semester.
void printSemesterResult(const char* semester, const char* todayDate);

// Group students by dept field using nested loops and parallel arrays.
// Shows count, avg CGPA, pass rate per dept.
void printDepartmentSummary();

// Redirect cout to an ofstream, run the chosen report, then restore cout.
// Saves output to a .txt file named by the report type.
void exportReportToFile(ReportType type, const char* semester,
                        const char* todayDate);

#endif // REPORTS_H
