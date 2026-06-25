#ifndef STUDENT_OPS_H
#define STUDENT_OPS_H

#include "filehandler.h"

// -------------------------------------------------------------------------
// Column indices for students.txt
// Header: roll, name, dept, cgpa, status
// -------------------------------------------------------------------------
const int STU_COL_ROLL   = 0;
const int STU_COL_NAME   = 1;
const int STU_COL_DEPT   = 2;
const int STU_COL_CGPA   = 3;
const int STU_COL_STATUS = 4;

const char STUDENTS_FILE[] = "students.txt";

// -------------------------------------------------------------------------
// AddResult: return codes for addStudent()
// -------------------------------------------------------------------------
enum AddResult {
    ADD_SUCCESS        = 0,
    ADD_INVALID_ROLL   = 1,   // format not BSAI-YY-XXX
    ADD_DUPLICATE_ROLL = 2,   // roll already exists
    ADD_INVALID_NAME   = 3,   // name contains digits
    ADD_INVALID_CGPA   = 4    // CGPA not in [0.0, 4.0]
};

// -------------------------------------------------------------------------
// ResultList: variable-length array of Rows returned by search/list funcs.
// Declared with fixed max to avoid dynamic allocation.
// -------------------------------------------------------------------------
const int MAX_RESULT = 500;
struct ResultList {
    Row  rows[MAX_RESULT];
    int  count;
};

// =========================================================================
// Public API
// =========================================================================

// Validate roll format BSAI-YY-XXX using substr-style char checks (no regex).
// Returns true if valid.
bool validateRoll(const char* roll);

// Validate that name contains no digit characters.
bool validateName(const char* name);

// Add a student.  Validates roll, checks for duplicates, validates name
// and CGPA, then appends to students.txt.
// Returns an AddResult code.
AddResult addStudent(const char* roll, const char* name,
                     const char* dept, double cgpa);

// Return index into table of the student with given roll, or -1.
int searchByRoll(const Table* table, const char* roll);

// Fill result with all rows where name contains the substring query.
void searchByName(const Table* table, const char* query, ResultList* result);

// Update a single field (NOT roll) for a student.
// fieldCol: one of STU_COL_NAME / STU_COL_DEPT / STU_COL_CGPA / STU_COL_STATUS
// Returns true on success.
bool updateStudent(const char* roll, int fieldCol, const char* newValue);

// Set status to "inactive" without removing the row.
bool softDelete(const char* roll);

// Fill result with all active students sorted by roll number (selection sort).
void listActiveStudents(const Table* table, ResultList* result);

// Print a formatted student table to stdout.
void printStudentTable(const ResultList* list);

// Load the students table from file into a caller-supplied Table*.
// (Caller must supply a static/global Table to avoid stack overflow.)
void loadStudents(Table* out);

#endif // STUDENT_OPS_H
