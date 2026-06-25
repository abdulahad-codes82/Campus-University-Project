// grades.cpp
// Campus Analytics Engine - M5: Grades
// Enter marks, compute weighted totals, letter grades, semester GPA,
// class statistics, and apply attendance penalty.
// No STL, no <algorithm>, no <ctime>. All sorting done with bubble sort.
// Depends on: filehandler, student_ops, attendance

#include "grades.h"
#include "attendance.h"
#include "course_ops.h"
#include "filehandler.h"
#include <iostream>
#include <iomanip>

// =========================================================================
// gradeToPoints
// Maps letter grade string to GPA point value.
// =========================================================================
double gradeToPoints(const char* grade) {
    if (strEqual(grade, "A"))  return 4.0;
    if (strEqual(grade, "B+")) return 3.5;
    if (strEqual(grade, "B"))  return 3.0;
    if (strEqual(grade, "C+")) return 2.5;
    if (strEqual(grade, "C"))  return 2.0;
    if (strEqual(grade, "D"))  return 1.0;
    return 0.0;  // "F" or unknown
}

// =========================================================================
// bestThreeOfFive
// Finds the best 3 scores out of n WITHOUT sorting.
// Algorithm:
//   Pass 1: find and exclude the index of the lowest value.
//   Pass 2: find and exclude the index of the next lowest value.
//   Pass 3: average the remaining values.
// Handles n < 3 by returning the average of all available scores.
// =========================================================================
double bestThreeOfFive(const double* marks, int n) {
    if (n <= 0) return 0.0;
    if (n <= 2) {
        // n < 3 edge case: average all available
        double sum = 0.0;
        for (int i = 0; i < n; i++) sum += marks[i];
        return sum / n;
    }

    // We need to drop (n - 3) lowest values if n > 3, or drop 2 if n == 5/4
    int toDrop = (n > 3) ? (n - 3) : 0;
    // For n==3, toDrop=0; for n==4, toDrop=1; for n==5, toDrop=2

    bool excluded[5] = { false, false, false, false, false };

    // Drop the lowest 'toDrop' values one at a time
    for (int d = 0; d < toDrop; d++) {
        int minIdx = -1;
        for (int i = 0; i < n; i++) {
            if (excluded[i]) continue;
            if (minIdx == -1 || marks[i] < marks[minIdx])
                minIdx = i;
        }
        if (minIdx != -1) excluded[minIdx] = true;
    }

    // Average the remaining (up to 3) values
    double sum   = 0.0;
    int    count = 0;
    for (int i = 0; i < n; i++) {
        if (!excluded[i]) {
            sum += marks[i];
            count++;
        }
    }
    return (count > 0) ? (sum / count) : 0.0;
}

// =========================================================================
// computeWeightedTotal
// quiz*0.10 + asgn*0.10 + mid*0.30 + final*0.50
// All inputs are already on a 0-100 scale.
// =========================================================================
double computeWeightedTotal(double quizAvg, double asgnAvg,
                             double mid, double final_) {
    return (quizAvg  * 0.10)
         + (asgnAvg  * 0.10)
         + (mid      * 0.30)
         + (final_   * 0.50);
}

// =========================================================================
// getLetterGrade
// Threshold mapping as specified.
// Returns a pointer to a string literal — caller must not free it.
// =========================================================================
const char* getLetterGrade(double total) {
    if (total >= 85.0) return "A";
    if (total >= 80.0) return "B+";
    if (total >= 70.0) return "B";
    if (total >= 65.0) return "C+";
    if (total >= 60.0) return "C";
    if (total >= 50.0) return "D";
    return "F";
}

// =========================================================================
// applyAttendancePenalty
// If attendance < 75%, finds the grades.txt row and overwrites letter_grade
// with "F", regardless of the numeric total.
// =========================================================================
void applyAttendancePenalty(const char* roll, const char* courseCode,
                             const char* semester) {
    AttendanceStats att = getAttendancePct(roll, courseCode);

    if (att.percentage < 75.0) {
        static Table grades;
        readTXT(GRADES_FILE, &grades);

        // Find the matching grade row
        for (int r = 0; r < grades.rowCount; r++) {
            if (strEqual(grades.rows[r].fields[GRD_COL_ROLL],   roll)       &&
                strEqual(grades.rows[r].fields[GRD_COL_COURSE], courseCode) &&
                strEqual(grades.rows[r].fields[GRD_COL_SEM],    semester)) {
                strCopy(grades.rows[r].fields[GRD_COL_GRADE], "F");
                break;
            }
        }
        writeTXT(GRADES_FILE, &grades);

        std::cout << "  [PENALTY] Attendance " << std::fixed
                  << std::setprecision(1) << att.percentage
                  << "% < 75% — grade overridden to F for "
                  << roll << " in " << courseCode << "\n";
    }
}

// =========================================================================
// enterMarks
// Interactive entry of quiz, assignment, mid, and final marks.
// Validates ranges, computes weighted total, saves to grades.txt.
// =========================================================================
void enterMarks(const char* roll, const char* courseCode,
                const char* semester) {
    MarksEntry entry;
    strCopy(entry.roll,       roll);
    strCopy(entry.courseCode, courseCode);
    strCopy(entry.semester,   semester);

    // --- Quiz marks (up to 5) ---
    std::cout << "  Enter number of quizzes (1-5): ";
    std::cin  >> entry.quizCount;
    if (entry.quizCount < 1) entry.quizCount = 1;
    if (entry.quizCount > 5) entry.quizCount = 5;

    for (int i = 0; i < entry.quizCount; i++) {
        double q = -1.0;
        while (q < 0.0 || q > 100.0) {
            std::cout << "    Quiz " << (i+1) << " (0-100): ";
            std::cin  >> q;
            if (q < 0.0 || q > 100.0)
                std::cout << "    [ERROR] Must be 0-100.\n";
        }
        entry.quizMarks[i] = q;
    }
    entry.quizAvg = bestThreeOfFive(entry.quizMarks, entry.quizCount);

    // --- Assignment marks (up to 5) ---
    std::cout << "  Enter number of assignments (1-5): ";
    std::cin  >> entry.asgCount;
    if (entry.asgCount < 1) entry.asgCount = 1;
    if (entry.asgCount > 5) entry.asgCount = 5;

    double asgnSum = 0.0;
    for (int i = 0; i < entry.asgCount; i++) {
        double a = -1.0;
        while (a < 0.0 || a > 100.0) {
            std::cout << "    Assignment " << (i+1) << " (0-100): ";
            std::cin  >> a;
            if (a < 0.0 || a > 100.0)
                std::cout << "    [ERROR] Must be 0-100.\n";
        }
        entry.assignments[i] = a;
        asgnSum += a;
    }
    entry.asgnAvg = asgnSum / entry.asgCount;

    // --- Mid (out of 40 → scaled to 100) ---
    double mid = -1.0;
    while (mid < 0.0 || mid > 40.0) {
        std::cout << "  Mid-term marks (0-40): ";
        std::cin  >> mid;
        if (mid < 0.0 || mid > 40.0)
            std::cout << "  [ERROR] Must be 0-40.\n";
    }
    entry.midMarks = (mid / 40.0) * 100.0;   // scale to 100

    // --- Final (out of 60 → scaled to 100) ---
    double fin = -1.0;
    while (fin < 0.0 || fin > 60.0) {
        std::cout << "  Final exam marks (0-60): ";
        std::cin  >> fin;
        if (fin < 0.0 || fin > 60.0)
            std::cout << "  [ERROR] Must be 0-60.\n";
    }
    entry.finalMarks = (fin / 60.0) * 100.0;  // scale to 100

    // --- Compute weighted total and letter grade ---
    entry.weightedTotal = computeWeightedTotal(entry.quizAvg, entry.asgnAvg,
                                               entry.midMarks, entry.finalMarks);
    strCopy(entry.letterGrade, getLetterGrade(entry.weightedTotal));

    // --- Format total as string (2 decimal places) ---
    char totalStr[16];
    int  wh = (int)entry.weightedTotal;
    int  fr = (int)((entry.weightedTotal - wh) * 100.0 + 0.5);
    char wBuf[8], fBuf[8];
    intToStr(wh, wBuf);
    if (fr < 10) { fBuf[0]='0'; intToStr(fr, fBuf+1); }
    else          { intToStr(fr, fBuf); }
    int ci = 0;
    for (int i = 0; wBuf[i]; i++) totalStr[ci++] = wBuf[i];
    totalStr[ci++] = '.';
    for (int i = 0; fBuf[i]; i++) totalStr[ci++] = fBuf[i];
    totalStr[ci] = '\0';

    // --- Check for existing record (update vs append) ---
    static Table grades;
    readTXT(GRADES_FILE, &grades);

    bool updated = false;
    for (int r = 0; r < grades.rowCount; r++) {
        if (strEqual(grades.rows[r].fields[GRD_COL_ROLL],   roll)       &&
            strEqual(grades.rows[r].fields[GRD_COL_COURSE], courseCode) &&
            strEqual(grades.rows[r].fields[GRD_COL_SEM],    semester)) {
            strCopy(grades.rows[r].fields[GRD_COL_TOTAL], totalStr);
            strCopy(grades.rows[r].fields[GRD_COL_GRADE], entry.letterGrade);
            updated = true;
            break;
        }
    }

    if (updated) {
        writeTXT(GRADES_FILE, &grades);
    } else {
        Row row = makeRow(roll, courseCode, semester, totalStr, entry.letterGrade);
        appendTXT(GRADES_FILE, row);
    }

    // --- Apply attendance penalty (may override grade to F) ---
    applyAttendancePenalty(roll, courseCode, semester);

    std::cout << "\n  [RESULT] " << roll << " | " << courseCode
              << " | Total: " << std::fixed << std::setprecision(2)
              << entry.weightedTotal << " | Grade: " << entry.letterGrade << "\n";
}

// =========================================================================
// computeGPA
// Credit-weighted average of GPA points across all courses in a semester.
// Manual loop — no algorithm library.
// gradeToPoints maps letter grade → 4.0 scale points.
// Formula: sum(credits * points) / sum(credits)
// =========================================================================
double computeGPA(const char* roll, const char* semester,
                  const Table* grades, const Table* /*enrollments*/,
                  const Table* courses) {
    double totalPoints  = 0.0;
    int    totalCredits = 0;

    for (int g = 0; g < grades->rowCount; g++) {
        if (!strEqual(grades->rows[g].fields[GRD_COL_ROLL], roll))   continue;
        if (!strEqual(grades->rows[g].fields[GRD_COL_SEM],  semester)) continue;

        const char* courseCode = grades->rows[g].fields[GRD_COL_COURSE];
        const char* grade      = grades->rows[g].fields[GRD_COL_GRADE];

        // Find credit hours for this course (inner loop over courses)
        int credits = 0;
        for (int c = 0; c < courses->rowCount; c++) {
            if (strEqual(courses->rows[c].fields[CRS_COL_CODE], courseCode)) {
                credits = strToInt(courses->rows[c].fields[CRS_COL_CREDITS]);
                break;
            }
        }

        totalPoints  += credits * gradeToPoints(grade);
        totalCredits += credits;
    }

    return (totalCredits > 0) ? (totalPoints / totalCredits) : 0.0;
}

// =========================================================================
// computeClassStats
// Collects all weighted totals for courseCode+semester.
// Computes highest, lowest, mean with one pass.
// Median: copies totals to a local array, sorts with BUBBLE SORT (no STL),
//         then picks the middle element.
// =========================================================================
Stats computeClassStats(const char* courseCode, const char* semester,
                        const Table* grades) {
    Stats stats = { 0.0, 0.0, 0.0, 0.0, 0 };

    // Collect totals
    const int MAX_CLASS = 500;
    double totals[MAX_CLASS];
    int    count = 0;

    for (int r = 0; r < grades->rowCount; r++) {
        if (!strEqual(grades->rows[r].fields[GRD_COL_COURSE], courseCode)) continue;
        if (!strEqual(grades->rows[r].fields[GRD_COL_SEM],    semester))   continue;
        if (count < MAX_CLASS) {
            totals[count++] = strToDouble(grades->rows[r].fields[GRD_COL_TOTAL]);
        }
    }

    if (count == 0) return stats;
    stats.count = count;

    // Highest, lowest, mean in a single accumulator pass
    stats.highest = totals[0];
    stats.lowest  = totals[0];
    double sum    = 0.0;
    for (int i = 0; i < count; i++) {
        if (totals[i] > stats.highest) stats.highest = totals[i];
        if (totals[i] < stats.lowest)  stats.lowest  = totals[i];
        sum += totals[i];
    }
    stats.mean = sum / count;

    // Bubble sort local copy for median — no STL sort()
    double sorted[MAX_CLASS];
    for (int i = 0; i < count; i++) sorted[i] = totals[i];

    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            if (sorted[j] > sorted[j+1]) {
                double tmp   = sorted[j];
                sorted[j]    = sorted[j+1];
                sorted[j+1]  = tmp;
            }
        }
    }

    // Median: middle element (lower middle for even count)
    if (count % 2 == 1)
        stats.median = sorted[count / 2];
    else
        stats.median = (sorted[count/2 - 1] + sorted[count/2]) / 2.0;

    return stats;
}

// =========================================================================
// printStudentGrades
// Full grade sheet for one student: all courses, totals, grades, GPA.
// =========================================================================
void printStudentGrades(const char* roll, const char* semester,
                        const Table* grades, const Table* courses) {
    std::cout << "\n" << std::string(65, '=') << "\n";
    std::cout << "  GRADE SHEET  |  Roll: " << roll
              << "  |  Semester: " << semester << "\n";
    std::cout << std::string(65, '=') << "\n";
    std::cout << std::left
              << std::setw(12) << "Course"
              << std::setw(26) << "Title"
              << std::setw(10) << "Credits"
              << std::setw(10) << "Total"
              << std::setw(8)  << "Grade"
              << "\n";
    std::cout << std::string(65, '-') << "\n";

    int    found = 0;
    static Table enrollments;
    readTXT(ENROLLMENTS_FILE, &enrollments);

    for (int g = 0; g < grades->rowCount; g++) {
        if (!strEqual(grades->rows[g].fields[GRD_COL_ROLL], roll))    continue;
        if (!strEqual(grades->rows[g].fields[GRD_COL_SEM],  semester)) continue;

        const char* code  = grades->rows[g].fields[GRD_COL_COURSE];
        const char* total = grades->rows[g].fields[GRD_COL_TOTAL];
        const char* grade = grades->rows[g].fields[GRD_COL_GRADE];

        // Lookup course title and credits
        const char* title   = "N/A";
        const char* credits = "?";
        for (int c = 0; c < courses->rowCount; c++) {
            if (strEqual(courses->rows[c].fields[CRS_COL_CODE], code)) {
                title   = courses->rows[c].fields[CRS_COL_TITLE];
                credits = courses->rows[c].fields[CRS_COL_CREDITS];
                break;
            }
        }

        std::cout << std::left
                  << std::setw(12) << code
                  << std::setw(26) << title
                  << std::setw(10) << credits
                  << std::setw(10) << total
                  << std::setw(8)  << grade
                  << "\n";
        found++;
    }

    if (found == 0) {
        std::cout << "  (no grade records for this semester)\n";
    }

    std::cout << std::string(65, '-') << "\n";

    // Compute and display GPA
    double gpa = computeGPA(roll, semester, grades, &enrollments, courses);
    std::cout << std::right << std::setw(58) << "Semester GPA: "
              << std::fixed << std::setprecision(2) << gpa << "\n";
    std::cout << std::string(65, '=') << "\n\n";
}

// =========================================================================
// printClassStats
// =========================================================================
void printClassStats(const char* courseCode, const char* semester,
                     const Table* grades) {
    Stats s = computeClassStats(courseCode, semester, grades);

    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "  Class Statistics: " << courseCode
              << " | " << semester << "\n";
    std::cout << std::string(50, '-') << "\n";

    if (s.count == 0) {
        std::cout << "  No grade records found.\n";
        std::cout << std::string(50, '=') << "\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Students Graded : " << s.count     << "\n";
    std::cout << "  Highest         : " << s.highest   << "\n";
    std::cout << "  Lowest          : " << s.lowest    << "\n";
    std::cout << "  Mean (Average)  : " << s.mean      << "\n";
    std::cout << "  Median          : " << s.median    << "\n";
    std::cout << std::string(50, '=') << "\n\n";
}
