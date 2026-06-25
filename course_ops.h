#ifndef COURSE_OPS_H
#define COURSE_OPS_H

#include "filehandler.h"
#include "student_ops.h"

// -------------------------------------------------------------------------
// Column indices for courses.txt
// Header: code, title, credits, seats, prereq
// -------------------------------------------------------------------------
const int CRS_COL_CODE    = 0;
const int CRS_COL_TITLE   = 1;
const int CRS_COL_CREDITS = 2;
const int CRS_COL_SEATS   = 3;
const int CRS_COL_PREREQ  = 4;

// Column indices for enrollments.txt
// Header: roll, course_code, semester, status
const int ENR_COL_ROLL     = 0;
const int ENR_COL_COURSE   = 1;
const int ENR_COL_SEM      = 2;
const int ENR_COL_STATUS   = 3;

const char COURSES_FILE[]     = "courses.txt";
const char ENROLLMENTS_FILE[] = "enrollments.txt";
const char GRADES_FILE[]      = "grades.txt";   // read by checkPrerequisite

const int MAX_CREDIT_LOAD = 21;  // max credit hours per semester

// -------------------------------------------------------------------------
// EnrollResult: detailed success/failure reason returned by enrollStudent()
// -------------------------------------------------------------------------
enum EnrollResult {
    ENROLL_SUCCESS          = 0,
    ENROLL_STUDENT_INACTIVE = 1,   // student not active
    ENROLL_COURSE_NOT_FOUND = 2,   // course code doesn't exist
    ENROLL_NO_SEATS         = 3,   // enrolled count >= seats
    ENROLL_ALREADY_ENROLLED = 4,   // already has active enrollment
    ENROLL_CREDIT_OVERLOAD  = 5,   // would exceed 21 credit hours
    ENROLL_PREREQ_NOT_MET   = 6,   // prerequisite course not passed
    ENROLL_STUDENT_NOT_FOUND= 7    // roll doesn't exist at all
};

// -------------------------------------------------------------------------
// DropResult
// -------------------------------------------------------------------------
enum DropResult {
    DROP_SUCCESS            = 0,
    DROP_NOT_ENROLLED       = 1,   // no active enrollment found
    DROP_HAS_ATTENDANCE     = 2,   // attendance rows exist — cannot drop
    DROP_STUDENT_NOT_FOUND  = 3
};

// =========================================================================
// Public API
// =========================================================================

// Add a new course to courses.txt.
// Returns false if course code already exists.
bool addCourse(const char* code, const char* title,
               int credits, int seats, const char* prereq);

// Enroll student in course for a given semester.
// Performs all 6 checks listed in spec. Returns EnrollResult.
EnrollResult enrollStudent(const char* roll, const char* courseCode,
                           const char* semester);

// Drop a course enrollment.
// Only allowed if no attendance rows exist for roll+course+semester.
DropResult dropCourse(const char* roll, const char* courseCode,
                      const char* semester);

// Return total credit hours for all ACTIVE enrollments in a semester.
// Uses nested loop over enrollments and courses tables.
int getCreditLoad(const char* roll, const char* semester,
                  const Table* enrollments, const Table* courses);

// Check if student has passed the prerequisite for a course.
// Looks up prereq field; if "NONE", returns true immediately.
// Otherwise scans grades.txt for a non-F grade in that course.
bool checkPrerequisite(const char* roll, const char* courseCode,
                       const Table* courses);

// Fill result with all actively enrolled students in a given course+semester.
void listEnrolledStudents(const char* courseCode, const char* semester,
                          const Table* enrollments, const Table* students,
                          ResultList* result);

// Count how many students are currently ACTIVE-enrolled in a course.
int countEnrolled(const char* courseCode, const Table* enrollments);

// Print human-readable EnrollResult message.
void printEnrollResult(EnrollResult r);

// Print human-readable DropResult message.
void printDropResult(DropResult r);

// Print a formatted course list.
void printCourseTable(const Table* courses);

// Print enrollment list for a course.
void printEnrollmentList(const ResultList* list);

#endif // COURSE_OPS_H
