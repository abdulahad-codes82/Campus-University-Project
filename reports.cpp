// reports.cpp
// Campus Analytics Engine - M7: Reports
// Merit list, attendance defaulters, fee defaulters, semester result,
// department summary, and export-to-file.
//
// Sorting rules:
//   printMeritList        → selection sort by CGPA descending
//   printFeeDefaulters    → bubble sort inside getDefaulters() (fee_tracker)
//   printSemesterResult   → selection sort by roll ascending
//
// No STL, no <algorithm>, no <ctime>, no class.
// Depends on: grades, attendance, fee_tracker, student_ops, filehandler

#include "reports.h"
#include "grades.h"
#include "attendance.h"
#include "fee_tracker.h"
#include "course_ops.h"
#include "student_ops.h"
#include "filehandler.h"

#include <iostream>
#include <iomanip>
#include <fstream>

// =========================================================================
// Internal: print a thick border line of given width
// =========================================================================
static void border(char ch, int width) {
    for (int i = 0; i < width; i++) std::cout << ch;
    std::cout << "\n";
}

// =========================================================================
// printMeritList
// 1. Load all active students.
// 2. Selection sort by CGPA descending (manual — no STL).
// 3. Print ranked table.
// =========================================================================
void printMeritList() {
    static Table students;
    loadStudents(&students);

    // Collect active students into a ResultList
    ResultList active;
    listActiveStudents(&students, &active);   // already selection-sorted by roll
    int n = active.count;

    // Re-sort by CGPA descending using SELECTION SORT
    for (int i = 0; i < n - 1; i++) {
        int maxIdx = i;
        for (int j = i + 1; j < n; j++) {
            double cgpaJ = strToDouble(active.rows[j].fields[STU_COL_CGPA]);
            double cgpaM = strToDouble(active.rows[maxIdx].fields[STU_COL_CGPA]);
            if (cgpaJ > cgpaM) maxIdx = j;
        }
        if (maxIdx != i) {
            Row tmp            = active.rows[i];
            active.rows[i]     = active.rows[maxIdx];
            active.rows[maxIdx]= tmp;
        }
    }

    // Print
    const int W = 68;
    border('=', W);
    std::cout << "  MERIT LIST — ALL ACTIVE STUDENTS (sorted by CGPA descending)\n";
    border('=', W);
    std::cout << std::left
              << std::setw(6)  << "Rank"
              << std::setw(14) << "Roll"
              << std::setw(24) << "Name"
              << std::setw(8)  << "Dept"
              << std::setw(8)  << "CGPA"
              << "\n";
    border('-', W);

    for (int i = 0; i < n; i++) {
        const Row& r = active.rows[i];
        std::cout << std::left
                  << std::setw(6)  << (i + 1)
                  << std::setw(14) << r.fields[STU_COL_ROLL]
                  << std::setw(24) << r.fields[STU_COL_NAME]
                  << std::setw(8)  << r.fields[STU_COL_DEPT]
                  << std::setw(8)  << r.fields[STU_COL_CGPA]
                  << "\n";
    }

    border('=', W);
    std::cout << "  Total active students: " << n << "\n\n";
}

// =========================================================================
// printAttendanceDefaulters
// 1. Call getShortageList() from attendance module.
// 2. Join with students.txt to get names.
// 3. Print formatted table.
// =========================================================================
void printAttendanceDefaulters() {
    ShortageList shortage;
    getShortageList(&shortage);

    static Table students;
    loadStudents(&students);

    const int W = 72;
    border('=', W);
    std::cout << "  ATTENDANCE DEFAULTERS  (attendance < 75%)\n";
    border('=', W);

    if (shortage.count == 0) {
        std::cout << "  No attendance defaulters found.\n";
        border('=', W);
        std::cout << "\n";
        return;
    }

    std::cout << std::left
              << std::setw(14) << "Roll"
              << std::setw(22) << "Name"
              << std::setw(12) << "Course"
              << std::setw(8)  << "Present"
              << std::setw(8)  << "Late"
              << std::setw(8)  << "Absent"
              << std::setw(10) << "Pct%"
              << "\n";
    border('-', W);

    std::cout << std::fixed << std::setprecision(1);
    for (int i = 0; i < shortage.count; i++) {
        const AttendanceStats& s = shortage.entries[i];

        // Look up name
        int sIdx = findRow(&students, STU_COL_ROLL, s.roll);
        const char* name = (sIdx != -1)
                           ? students.rows[sIdx].fields[STU_COL_NAME]
                           : "(unknown)";

        std::cout << std::left
                  << std::setw(14) << s.roll
                  << std::setw(22) << name
                  << std::setw(12) << s.courseCode
                  << std::setw(8)  << s.present
                  << std::setw(8)  << s.late
                  << std::setw(8)  << s.absent
                  << std::setw(10) << s.percentage
                  << "\n";
    }

    border('=', W);
    std::cout << "  Total defaulters: " << shortage.count << "\n\n";
}

// =========================================================================
// printFeeDefaulters
// Calls getDefaulters() (which does its own bubble sort by balance desc).
// Adds "weeks overdue" column via daysBetween / 7.
// =========================================================================
void printFeeDefaulters(const char* todayDate) {
    DefaulterList dlist;
    getDefaulters(&dlist, todayDate);

    const int W = 80;
    border('=', W);
    std::cout << "  FEE DEFAULTERS  (balance > 0, past due date) — "
              << todayDate << "\n";
    border('=', W);

    if (dlist.count == 0) {
        std::cout << "  No fee defaulters.\n";
        border('=', W);
        std::cout << "\n";
        return;
    }

    std::cout << std::left
              << std::setw(14) << "Roll"
              << std::setw(10) << "Semester"
              << std::setw(12) << "Due"
              << std::setw(12) << "Paid"
              << std::setw(12) << "Balance"
              << std::setw(10) << "Fine"
              << std::setw(10) << "Wks Late"
              << "\n";
    border('-', W);

    std::cout << std::fixed << std::setprecision(2);
    for (int i = 0; i < dlist.count; i++) {
        const FeeRecord& r = dlist.entries[i];
        long daysLate = daysBetween(r.dueDate, todayDate);
        long weeks    = (daysLate > 0) ? daysLate / 7 : 0;

        std::cout << std::left
                  << std::setw(14) << r.roll
                  << std::setw(10) << r.semester
                  << std::setw(12) << r.amountDue
                  << std::setw(12) << r.amountPaid
                  << std::setw(12) << r.balance
                  << std::setw(10) << r.lateFine
                  << std::setw(10) << weeks
                  << "\n";
    }

    border('=', W);
    std::cout << "  Total fee defaulters: " << dlist.count << "\n\n";
}

// =========================================================================
// printSemesterResult
// Full result sheet for all students who have grade records in `semester`.
// Columns: roll, name, course, total, grade, attendance%, GPA.
// Students sorted by roll (selection sort).
// =========================================================================
void printSemesterResult(const char* semester, const char* /*todayDate*/) {
    static Table grades;
    static Table students;
    static Table courses;
    static Table enrollments;

    readTXT(GRADES_FILE,      &grades);
    loadStudents(&students);
    readTXT(COURSES_FILE,     &courses);
    readTXT(ENROLLMENTS_FILE, &enrollments);

    // Collect unique rolls that have grades in this semester
    const int MAX_ROLLS = 500;
    char  seenRolls[MAX_ROLLS][MAX_FIELD_LEN];
    int   seenCount = 0;

    for (int g = 0; g < grades.rowCount; g++) {
        if (!strEqual(grades.rows[g].fields[GRD_COL_SEM], semester)) continue;

        const char* roll = grades.rows[g].fields[GRD_COL_ROLL];
        bool found = false;
        for (int k = 0; k < seenCount; k++) {
            if (strEqual(seenRolls[k], roll)) { found = true; break; }
        }
        if (!found && seenCount < MAX_ROLLS)
            strCopy(seenRolls[seenCount++], roll);
    }

    // Selection sort rolls ascending (lexicographic)
    for (int i = 0; i < seenCount - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < seenCount; j++) {
            const char* a = seenRolls[j];
            const char* b = seenRolls[minIdx];
            int k = 0;
            while (a[k] && b[k] && a[k] == b[k]) k++;
            if (a[k] < b[k]) minIdx = j;
        }
        if (minIdx != i) {
            char tmp[MAX_FIELD_LEN];
            strCopy(tmp,              seenRolls[i]);
            strCopy(seenRolls[i],     seenRolls[minIdx]);
            strCopy(seenRolls[minIdx],tmp);
        }
    }

    // Print header
    const int W = 80;
    border('=', W);
    std::cout << "  SEMESTER RESULT SHEET  |  Semester: " << semester << "\n";
    border('=', W);

    if (seenCount == 0) {
        std::cout << "  No grade records for semester: " << semester << "\n";
        border('=', W);
        return;
    }

    // For each student print all their courses in this semester
    for (int s = 0; s < seenCount; s++) {
        const char* roll = seenRolls[s];

        // Look up student name
        int sIdx = findRow(&students, STU_COL_ROLL, roll);
        const char* name = (sIdx != -1)
                           ? students.rows[sIdx].fields[STU_COL_NAME]
                           : "(unknown)";

        std::cout << "  Student: " << roll << "  |  " << name << "\n";
        border('-', W);
        std::cout << std::left
                  << std::setw(10) << "Course"
                  << std::setw(24) << "Title"
                  << std::setw(8)  << "Credits"
                  << std::setw(10) << "Total"
                  << std::setw(6)  << "Grade"
                  << std::setw(10) << "Att%"
                  << std::setw(10) << "Status"
                  << "\n";
        border('-', W);

        // Print each course row
        for (int g = 0; g < grades.rowCount; g++) {
            if (!strEqual(grades.rows[g].fields[GRD_COL_ROLL], roll))    continue;
            if (!strEqual(grades.rows[g].fields[GRD_COL_SEM],  semester)) continue;

            const char* code  = grades.rows[g].fields[GRD_COL_COURSE];
            const char* total = grades.rows[g].fields[GRD_COL_TOTAL];
            const char* grade = grades.rows[g].fields[GRD_COL_GRADE];

            // Look up course title + credits
            const char* title   = "N/A";
            const char* credits = "?";
            for (int c = 0; c < courses.rowCount; c++) {
                if (strEqual(courses.rows[c].fields[CRS_COL_CODE], code)) {
                    title   = courses.rows[c].fields[CRS_COL_TITLE];
                    credits = courses.rows[c].fields[CRS_COL_CREDITS];
                    break;
                }
            }

            // Attendance for this student+course
            AttendanceStats att = getAttendancePct(roll, code);
            const char* attStatus = (att.percentage >= 75.0 || att.totalSessions == 0)
                                    ? "OK" : "SHORTAGE";

            std::cout << std::left
                      << std::setw(10) << code
                      << std::setw(24) << title
                      << std::setw(8)  << credits
                      << std::setw(10) << total
                      << std::setw(6)  << grade
                      << std::fixed    << std::setprecision(1)
                      << std::setw(10) << att.percentage
                      << std::setw(10) << attStatus
                      << "\n";
        }

        // GPA row
        double gpa = computeGPA(roll, semester, &grades, &enrollments, &courses);
        border('-', W);
        std::cout << std::right << std::setw(W - 12) << "Semester GPA: "
                  << std::fixed << std::setprecision(2) << gpa << "\n";
        border('=', W);
    }
    std::cout << "\n";
}

// =========================================================================
// printDepartmentSummary
// Groups active students by dept using parallel arrays — no map/set.
// Shows: dept name, student count, average CGPA, pass rate (CGPA >= 2.0).
// =========================================================================
void printDepartmentSummary() {
    static Table students;
    loadStudents(&students);

    DeptSummary ds;
    ds.deptCount = 0;
    for (int i = 0; i < MAX_DEPTS; i++) {
        ds.names[i][0] = '\0';
        ds.count[i]    = 0;
        ds.cgpaSum[i]  = 0.0;
        ds.passCount[i]= 0;
    }

    // Scan active students — group by dept using nested loops + parallel arrays
    for (int r = 0; r < students.rowCount; r++) {
        if (!strEqual(students.rows[r].fields[STU_COL_STATUS], "active")) continue;

        const char* dept = students.rows[r].fields[STU_COL_DEPT];
        double      cgpa = strToDouble(students.rows[r].fields[STU_COL_CGPA]);

        // Find or create dept entry (linear search — no map)
        int dIdx = -1;
        for (int d = 0; d < ds.deptCount; d++) {
            if (strEqual(ds.names[d], dept)) { dIdx = d; break; }
        }
        if (dIdx == -1) {
            if (ds.deptCount < MAX_DEPTS) {
                dIdx = ds.deptCount++;
                strCopy(ds.names[dIdx], dept);
            } else continue;
        }

        ds.count[dIdx]++;
        ds.cgpaSum[dIdx] += cgpa;
        if (cgpa >= 2.0) ds.passCount[dIdx]++;
    }

    // Print
    const int W = 64;
    border('=', W);
    std::cout << "  DEPARTMENT SUMMARY\n";
    border('=', W);
    std::cout << std::left
              << std::setw(12) << "Dept"
              << std::setw(12) << "Students"
              << std::setw(14) << "Avg CGPA"
              << std::setw(14) << "Pass Rate%"
              << std::setw(12) << "Passing"
              << "\n";
    border('-', W);

    std::cout << std::fixed << std::setprecision(2);
    for (int d = 0; d < ds.deptCount; d++) {
        double avgCgpa   = (ds.count[d] > 0)
                           ? ds.cgpaSum[d] / ds.count[d] : 0.0;
        double passRate  = (ds.count[d] > 0)
                           ? (double)ds.passCount[d] / ds.count[d] * 100.0 : 0.0;

        std::cout << std::left
                  << std::setw(12) << ds.names[d]
                  << std::setw(12) << ds.count[d]
                  << std::setw(14) << avgCgpa
                  << std::setw(14) << passRate
                  << std::setw(12) << ds.passCount[d]
                  << "\n";
    }

    border('=', W);
    std::cout << "  Total departments: " << ds.deptCount << "\n\n";
}

// =========================================================================
// exportReportToFile
// Technique: save cout's rdbuf, replace with ofstream's rdbuf,
// run the report (all its std::cout calls now go to the file),
// then restore cout's rdbuf.
// This satisfies the spec: "Redirects cout to ofstream... Restores cout after."
// =========================================================================
void exportReportToFile(ReportType type, const char* semester,
                        const char* todayDate) {
    // Build filename from report type
    const char* fname = "report_unknown.txt";
    switch (type) {
        case REPORT_MERIT_LIST:         fname = "report_merit_list.txt";         break;
        case REPORT_ATTENDANCE_DEFAULT: fname = "report_attendance_default.txt"; break;
        case REPORT_FEE_DEFAULT:        fname = "report_fee_defaulters.txt";     break;
        case REPORT_SEMESTER_RESULT:    fname = "report_semester_result.txt";    break;
        case REPORT_DEPT_SUMMARY:       fname = "report_dept_summary.txt";       break;
    }

    std::ofstream ofs(fname);
    if (!ofs.is_open()) {
        std::cout << "[ERROR] Cannot open file for export: " << fname << "\n";
        return;
    }

    // Redirect cout → file
    std::streambuf* origBuf = std::cout.rdbuf(ofs.rdbuf());

    // Run the chosen report (all output now goes to ofs)
    switch (type) {
        case REPORT_MERIT_LIST:         printMeritList();                          break;
        case REPORT_ATTENDANCE_DEFAULT: printAttendanceDefaulters();               break;
        case REPORT_FEE_DEFAULT:        printFeeDefaulters(todayDate);             break;
        case REPORT_SEMESTER_RESULT:    printSemesterResult(semester, todayDate);  break;
        case REPORT_DEPT_SUMMARY:       printDepartmentSummary();                  break;
    }

    // Restore cout
    std::cout.rdbuf(origBuf);
    ofs.close();

    // Confirm to actual terminal
    std::cout << "[OK] Report exported to: " << fname << "\n";
}
