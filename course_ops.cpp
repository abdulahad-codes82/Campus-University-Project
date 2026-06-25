// course_ops.cpp
// Campus Analytics Engine - M3: Course Operations
// Enrollment, drop, credit-load validation, prerequisite check.
// No STL, no <algorithm>, no <ctime>. Manual nested loops throughout.
// Depends on: filehandler, student_ops

#include "course_ops.h"
#include "filehandler.h"
#include "student_ops.h"
#include <iostream>
#include <iomanip>

// =========================================================================
// addCourse
// Appends a new course row; checks for duplicate code first.
// =========================================================================
bool addCourse(const char* code, const char* title,
               int credits, int seats, const char* prereq) {
    static Table courses;
    readTXT(COURSES_FILE, &courses);

    if (rowExists(&courses, CRS_COL_CODE, code)) {
        std::cout << "[ERROR] Course already exists: " << code << "\n";
        return false;
    }

    // Convert ints to strings
    char credBuf[8], seatBuf[8];
    intToStr(credits, credBuf);
    intToStr(seats,   seatBuf);

    Row row = makeRow(code, title, credBuf, seatBuf, prereq);
    appendTXT(COURSES_FILE, row);
    return true;
}

// =========================================================================
// countEnrolled
// Count active enrollment rows for a given course code.
// Linear scan — no STL.
// =========================================================================
int countEnrolled(const char* courseCode, const Table* enrollments) {
    int count = 0;
    for (int r = 0; r < enrollments->rowCount; r++) {
        if (strEqual(enrollments->rows[r].fields[ENR_COL_COURSE], courseCode) &&
            strEqual(enrollments->rows[r].fields[ENR_COL_STATUS], "enrolled")) {
            count++;
        }
    }
    return count;
}

// =========================================================================
// getCreditLoad
// Nested loop: for each active enrollment of this student this semester,
// look up credit hours in courses table and accumulate.
// Exactly as specified: nested loop over enrollments and courses files.
// =========================================================================
int getCreditLoad(const char* roll, const char* semester,
                  const Table* enrollments, const Table* courses) {
    int total = 0;

    // Outer loop: every enrollment row
    for (int e = 0; e < enrollments->rowCount; e++) {
        // Must match roll, semester, and be active
        if (!strEqual(enrollments->rows[e].fields[ENR_COL_ROLL], roll))     continue;
        if (!strEqual(enrollments->rows[e].fields[ENR_COL_SEM],  semester)) continue;
        if (!strEqual(enrollments->rows[e].fields[ENR_COL_STATUS], "enrolled")) continue;

        const char* cCode = enrollments->rows[e].fields[ENR_COL_COURSE];

        // Inner loop: find matching course to get credit hours
        for (int c = 0; c < courses->rowCount; c++) {
            if (strEqual(courses->rows[c].fields[CRS_COL_CODE], cCode)) {
                total += strToInt(courses->rows[c].fields[CRS_COL_CREDITS]);
                break;
            }
        }
    }
    return total;
}

// =========================================================================
// checkPrerequisite
// Look up prereq field for the course.
// If "NONE" → pass immediately.
// Otherwise scan grades.txt (col layout: roll, course_code, ..., letter_grade)
// and confirm student has a non-F grade in the prereq course.
// grades.txt header: roll, course_code, semester, weighted_total, letter_grade
// =========================================================================
bool checkPrerequisite(const char* roll, const char* courseCode,
                       const Table* courses) {
    // Find the course row
    int cIdx = findRow(courses, CRS_COL_CODE, courseCode);
    if (cIdx == -1) return false;   // course doesn't exist — fail safe

    const char* prereq = courses->rows[cIdx].fields[CRS_COL_PREREQ];

    // "NONE" means no prerequisite
    if (strEqual(prereq, "NONE")) return true;

    // Load grades file and check
    static Table grades;
    readTXT(GRADES_FILE, &grades);

    // grades.txt cols: roll(0), course_code(1), semester(2),
    //                  weighted_total(3), letter_grade(4)
    for (int r = 0; r < grades.rowCount; r++) {
        if (strEqual(grades.rows[r].fields[0], roll) &&
            strEqual(grades.rows[r].fields[1], prereq)) {
            // Found a grade record — check it is not F
            if (!strEqual(grades.rows[r].fields[4], "F")) return true;
        }
    }
    return false;  // prereq course not passed
}

// =========================================================================
// enrollStudent
// Six sequential checks before enrollment is permitted:
//  1. Student exists and is active
//  2. Course exists
//  3. Seats available (enrolled count < seats)
//  4. Not already enrolled in this course this semester
//  5. Credit load would not exceed 21 hrs
//  6. Prerequisite passed (or is NONE)
// =========================================================================
EnrollResult enrollStudent(const char* roll, const char* courseCode,
                           const char* semester) {
    // Load required tables (static to avoid stack overflow)
    static Table students;
    static Table courses;
    static Table enrollments;

    readTXT(STUDENTS_FILE,    &students);
    readTXT(COURSES_FILE,     &courses);
    readTXT(ENROLLMENTS_FILE, &enrollments);

    // --- Check 1: student exists and is active ---
    int sIdx = findRow(&students, STU_COL_ROLL, roll);
    if (sIdx == -1) return ENROLL_STUDENT_NOT_FOUND;
    if (!strEqual(students.rows[sIdx].fields[STU_COL_STATUS], "active"))
        return ENROLL_STUDENT_INACTIVE;

    // --- Check 2: course exists ---
    int cIdx = findRow(&courses, CRS_COL_CODE, courseCode);
    if (cIdx == -1) return ENROLL_COURSE_NOT_FOUND;

    // --- Check 3: seats available ---
    int enrolled = countEnrolled(courseCode, &enrollments);
    int seats    = strToInt(courses.rows[cIdx].fields[CRS_COL_SEATS]);
    if (enrolled >= seats) return ENROLL_NO_SEATS;

    // --- Check 4: not already enrolled ---
    for (int r = 0; r < enrollments.rowCount; r++) {
        if (strEqual(enrollments.rows[r].fields[ENR_COL_ROLL],   roll)       &&
            strEqual(enrollments.rows[r].fields[ENR_COL_COURSE],  courseCode) &&
            strEqual(enrollments.rows[r].fields[ENR_COL_SEM],     semester)   &&
            strEqual(enrollments.rows[r].fields[ENR_COL_STATUS],  "enrolled")) {
            return ENROLL_ALREADY_ENROLLED;
        }
    }

    // --- Check 5: credit load ---
    int newCredits = strToInt(courses.rows[cIdx].fields[CRS_COL_CREDITS]);
    int currentLoad = getCreditLoad(roll, semester, &enrollments, &courses);
    if (currentLoad + newCredits > MAX_CREDIT_LOAD) return ENROLL_CREDIT_OVERLOAD;

    // --- Check 6: prerequisite ---
    if (!checkPrerequisite(roll, courseCode, &courses)) return ENROLL_PREREQ_NOT_MET;

    // --- All checks passed: append enrollment row ---
    Row row = makeRow(roll, courseCode, semester, "enrolled");
    appendTXT(ENROLLMENTS_FILE, row);
    return ENROLL_SUCCESS;
}

// =========================================================================
// dropCourse
// Only allowed when no attendance rows exist for roll+course+semester.
// Changes enrollment status to "dropped" — does NOT delete the row.
// =========================================================================
DropResult dropCourse(const char* roll, const char* courseCode,
                      const char* semester) {
    static Table students;
    static Table enrollments;
    static Table attendance;

    readTXT(STUDENTS_FILE,    &students);
    readTXT(ENROLLMENTS_FILE, &enrollments);
    readTXT("attendance_log.txt", &attendance);

    // Confirm student exists
    if (findRow(&students, STU_COL_ROLL, roll) == -1)
        return DROP_STUDENT_NOT_FOUND;

    // Find the active enrollment row index
    int enrollIdx = -1;
    for (int r = 0; r < enrollments.rowCount; r++) {
        if (strEqual(enrollments.rows[r].fields[ENR_COL_ROLL],   roll)       &&
            strEqual(enrollments.rows[r].fields[ENR_COL_COURSE],  courseCode) &&
            strEqual(enrollments.rows[r].fields[ENR_COL_SEM],     semester)   &&
            strEqual(enrollments.rows[r].fields[ENR_COL_STATUS],  "enrolled")) {
            enrollIdx = r;
            break;
        }
    }
    if (enrollIdx == -1) return DROP_NOT_ENROLLED;

    // Check attendance_log.txt for any row matching roll+course+semester
    // attendance_log cols: roll(0), course_code(1), date(2), status(3)
    // We match on roll and course_code (date not stored per semester here,
    // but a session for this combo means attendance exists)
    for (int r = 0; r < attendance.rowCount; r++) {
        if (strEqual(attendance.rows[r].fields[0], roll) &&
            strEqual(attendance.rows[r].fields[1], courseCode)) {
            return DROP_HAS_ATTENDANCE;
        }
    }

    // Safe to drop — update status field in enrollments table
    strCopy(enrollments.rows[enrollIdx].fields[ENR_COL_STATUS], "dropped");
    writeTXT(ENROLLMENTS_FILE, &enrollments);
    return DROP_SUCCESS;
}

// =========================================================================
// listEnrolledStudents
// Returns all actively enrolled students in a given course+semester.
// Joins enrollments table with students table by roll number.
// =========================================================================
void listEnrolledStudents(const char* courseCode, const char* semester,
                          const Table* enrollments, const Table* students,
                          ResultList* result) {
    result->count = 0;
    for (int e = 0; e < enrollments->rowCount; e++) {
        if (!strEqual(enrollments->rows[e].fields[ENR_COL_COURSE],  courseCode)) continue;
        if (!strEqual(enrollments->rows[e].fields[ENR_COL_SEM],     semester))   continue;
        if (!strEqual(enrollments->rows[e].fields[ENR_COL_STATUS],  "enrolled")) continue;

        // Find student details
        const char* roll = enrollments->rows[e].fields[ENR_COL_ROLL];
        int sIdx = findRow(students, STU_COL_ROLL, roll);
        if (sIdx != -1 && result->count < MAX_RESULT) {
            result->rows[result->count++] = students->rows[sIdx];
        }
    }
}

// =========================================================================
// Human-readable result printers
// =========================================================================
void printEnrollResult(EnrollResult r) {
    switch (r) {
        case ENROLL_SUCCESS:           std::cout << "[OK] Enrollment successful.\n"; break;
        case ENROLL_STUDENT_INACTIVE:  std::cout << "[FAIL] Student is inactive.\n"; break;
        case ENROLL_COURSE_NOT_FOUND:  std::cout << "[FAIL] Course not found.\n"; break;
        case ENROLL_NO_SEATS:          std::cout << "[FAIL] No seats available.\n"; break;
        case ENROLL_ALREADY_ENROLLED:  std::cout << "[FAIL] Already enrolled in this course.\n"; break;
        case ENROLL_CREDIT_OVERLOAD:   std::cout << "[FAIL] Credit load would exceed 21 hrs.\n"; break;
        case ENROLL_PREREQ_NOT_MET:    std::cout << "[FAIL] Prerequisite not met.\n"; break;
        case ENROLL_STUDENT_NOT_FOUND: std::cout << "[FAIL] Student not found.\n"; break;
    }
}

void printDropResult(DropResult r) {
    switch (r) {
        case DROP_SUCCESS:           std::cout << "[OK] Course dropped successfully.\n"; break;
        case DROP_NOT_ENROLLED:      std::cout << "[FAIL] No active enrollment found.\n"; break;
        case DROP_HAS_ATTENDANCE:    std::cout << "[FAIL] Cannot drop — attendance exists.\n"; break;
        case DROP_STUDENT_NOT_FOUND: std::cout << "[FAIL] Student not found.\n"; break;
    }
}

void printCourseTable(const Table* courses) {
    if (courses->rowCount == 0) {
        std::cout << "  (no courses on record)\n";
        return;
    }
    std::cout << std::string(72, '-') << "\n";
    std::cout << std::left
              << std::setw(10) << "Code"
              << std::setw(28) << "Title"
              << std::setw(9)  << "Credits"
              << std::setw(7)  << "Seats"
              << std::setw(12) << "Prereq"
              << "\n";
    std::cout << std::string(72, '-') << "\n";
    for (int r = 0; r < courses->rowCount; r++) {
        const Row& row = courses->rows[r];
        std::cout << std::left
                  << std::setw(10) << row.fields[CRS_COL_CODE]
                  << std::setw(28) << row.fields[CRS_COL_TITLE]
                  << std::setw(9)  << row.fields[CRS_COL_CREDITS]
                  << std::setw(7)  << row.fields[CRS_COL_SEATS]
                  << std::setw(12) << row.fields[CRS_COL_PREREQ]
                  << "\n";
    }
    std::cout << std::string(72, '-') << "\n";
}

void printEnrollmentList(const ResultList* list) {
    if (list->count == 0) {
        std::cout << "  (no enrolled students)\n";
        return;
    }
    std::cout << std::string(50, '-') << "\n";
    std::cout << std::left
              << std::setw(14) << "Roll"
              << std::setw(22) << "Name"
              << std::setw(8)  << "Dept"
              << "\n";
    std::cout << std::string(50, '-') << "\n";
    for (int i = 0; i < list->count; i++) {
        std::cout << std::left
                  << std::setw(14) << list->rows[i].fields[STU_COL_ROLL]
                  << std::setw(22) << list->rows[i].fields[STU_COL_NAME]
                  << std::setw(8)  << list->rows[i].fields[STU_COL_DEPT]
                  << "\n";
    }
    std::cout << std::string(50, '-') << "\n";
    std::cout << "  Total enrolled: " << list->count << "\n";
}
