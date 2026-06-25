// student_ops.cpp
// Campus Analytics Engine - M2: Student Operations
// Add, search, update, soft-delete students.
// Roll format validation with manual string/char operations — no regex.
// Sorting with selection sort — no STL, no <algorithm>.
// Depends on: filehandler

#include "student_ops.h"
#include "filehandler.h"
#include <iostream>
#include <iomanip>

// =========================================================================
// loadStudents
// Thin wrapper so callers don't need to type the filename.
// =========================================================================
void loadStudents(Table* out) {
    readTXT(STUDENTS_FILE, out);
}

// =========================================================================
// validateRoll
// Expected format:  B S A I - Y Y - X X X
// Indices:          0 1 2 3 4 5 6 7 8 9 10
//
// Rules (all checked with direct character comparisons, no regex):
//   [0..3]  == "BSAI"
//   [4]     == '-'
//   [5..6]  == two decimal digits (year)
//   [7]     == '-'
//   [8..10] == three decimal digits (sequence)
//   [11]    == '\0'  (exactly 11 characters total)
// =========================================================================
bool validateRoll(const char* roll) {
    // Must be exactly 11 characters
    if (strLen(roll) != 11) return false;

    // Prefix "BSAI"
    if (roll[0] != 'B') return false;
    if (roll[1] != 'S') return false;
    if (roll[2] != 'A') return false;
    if (roll[3] != 'I') return false;

    // First hyphen
    if (roll[4] != '-') return false;

    // Two-digit year
    if (roll[5] < '0' || roll[5] > '9') return false;
    if (roll[6] < '0' || roll[6] > '9') return false;

    // Second hyphen
    if (roll[7] != '-') return false;

    // Three-digit sequence number
    if (roll[8]  < '0' || roll[8]  > '9') return false;
    if (roll[9]  < '0' || roll[9]  > '9') return false;
    if (roll[10] < '0' || roll[10] > '9') return false;

    return true;
}

// =========================================================================
// validateName
// Returns false if any character in name is a digit ('0'..'9').
// =========================================================================
bool validateName(const char* name) {
    for (int i = 0; name[i] != '\0'; i++) {
        if (name[i] >= '0' && name[i] <= '9') return false;
    }
    // Name must not be empty
    if (strLen(name) == 0) return false;
    return true;
}

// =========================================================================
// addStudent
// Validates all fields, checks for duplicate roll, then appends row.
// =========================================================================
AddResult addStudent(const char* roll, const char* name,
                     const char* dept, double cgpa) {
    // 1. Validate roll format
    if (!validateRoll(roll)) return ADD_INVALID_ROLL;

    // 2. Check for duplicate — load current table
    // Use a static local to avoid stack overflow
    static Table students;
    loadStudents(&students);

    if (rowExists(&students, STU_COL_ROLL, roll)) return ADD_DUPLICATE_ROLL;

    // 3. Validate name
    if (!validateName(name)) return ADD_INVALID_NAME;

    // 4. Validate CGPA
    if (cgpa < 0.0 || cgpa > 4.0) return ADD_INVALID_CGPA;

    // 5. Convert CGPA double to string (manual, 2 decimal places)
    // e.g. 3.75 → "3.75"
    char cgpaStr[16];
    int  whole = (int)cgpa;
    int  frac  = (int)((cgpa - whole) * 100.0 + 0.5); // round to 2 dp
    char wBuf[8], fBuf[8];
    intToStr(whole, wBuf);
    // frac must always print two digits
    if (frac < 10) {
        fBuf[0] = '0';
        intToStr(frac, fBuf + 1);
    } else {
        intToStr(frac, fBuf);
    }
    // Build "whole.frac"
    int wi = 0, fi = 0, ci = 0;
    while (wBuf[wi] != '\0') cgpaStr[ci++] = wBuf[wi++];
    cgpaStr[ci++] = '.';
    while (fBuf[fi] != '\0') cgpaStr[ci++] = fBuf[fi++];
    cgpaStr[ci] = '\0';

    // 6. Append row to file
    Row row = makeRow(roll, name, dept, cgpaStr, "active");
    appendTXT(STUDENTS_FILE, row);

    return ADD_SUCCESS;
}

// =========================================================================
// searchByRoll
// Linear scan; returns index in table or -1.
// =========================================================================
int searchByRoll(const Table* table, const char* roll) {
    return findRow(table, STU_COL_ROLL, roll);
}

// =========================================================================
// searchByName
// Case-sensitive substring search through the name field.
// =========================================================================
void searchByName(const Table* table, const char* query, ResultList* result) {
    result->count = 0;
    for (int r = 0; r < table->rowCount; r++) {
        if (strContains(table->rows[r].fields[STU_COL_NAME], query)) {
            if (result->count < MAX_RESULT)
                result->rows[result->count++] = table->rows[r];
        }
    }
}

// =========================================================================
// updateStudent
// Load file → find row → update field → rewrite file.
// The roll field (col 0) cannot be updated.
// =========================================================================
bool updateStudent(const char* roll, int fieldCol, const char* newValue) {
    if (fieldCol == STU_COL_ROLL) {
        std::cout << "[ERROR] Roll number cannot be changed.\n";
        return false;
    }

    static Table students;
    loadStudents(&students);

    int idx = findRow(&students, STU_COL_ROLL, roll);
    if (idx == -1) {
        std::cout << "[ERROR] Student not found: " << roll << "\n";
        return false;
    }

    strCopy(students.rows[idx].fields[fieldCol], newValue);
    writeTXT(STUDENTS_FILE, &students);
    return true;
}

// =========================================================================
// softDelete
// Sets status field to "inactive". Row stays in file (soft delete).
// =========================================================================
bool softDelete(const char* roll) {
    return updateStudent(roll, STU_COL_STATUS, "inactive");
}

// =========================================================================
// listActiveStudents
// Collects all active rows, then sorts by roll using SELECTION SORT.
//
// Selection sort algorithm (manual, no STL):
//   For i = 0 to n-2:
//     Find the minimum roll in rows[i..n-1]
//     Swap rows[i] with that minimum row
//
// Roll comparison is lexicographic (works correctly for BSAI-YY-XXX
// because the format is fixed-width and zero-padded).
// =========================================================================
void listActiveStudents(const Table* table, ResultList* result) {
    result->count = 0;

    // Collect active students
    for (int r = 0; r < table->rowCount; r++) {
        if (strEqual(table->rows[r].fields[STU_COL_STATUS], "active")) {
            if (result->count < MAX_RESULT)
                result->rows[result->count++] = table->rows[r];
        }
    }

    // Selection sort by roll (lexicographic ascending)
    int n = result->count;
    for (int i = 0; i < n - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < n; j++) {
            // Compare roll strings character by character
            const char* a = result->rows[j].fields[STU_COL_ROLL];
            const char* b = result->rows[minIdx].fields[STU_COL_ROLL];
            int k = 0;
            while (a[k] != '\0' && b[k] != '\0' && a[k] == b[k]) k++;
            if (a[k] < b[k]) minIdx = j;  // a comes before b
        }
        // Swap
        if (minIdx != i) {
            Row tmp              = result->rows[i];
            result->rows[i]      = result->rows[minIdx];
            result->rows[minIdx] = tmp;
        }
    }
}

// =========================================================================
// printStudentTable
// Formatted console output with column headers and borders.
// Uses <iomanip> setw/left — permitted (not an algorithm library).
// =========================================================================
void printStudentTable(const ResultList* list) {
    if (list->count == 0) {
        std::cout << "  (no records to display)\n";
        return;
    }

    // Border
    std::cout << std::string(65, '-') << "\n";
    std::cout << std::left
              << std::setw(5)  << "#"
              << std::setw(14) << "Roll"
              << std::setw(22) << "Name"
              << std::setw(8)  << "Dept"
              << std::setw(8)  << "CGPA"
              << std::setw(10) << "Status"
              << "\n";
    std::cout << std::string(65, '-') << "\n";

    for (int i = 0; i < list->count; i++) {
        const Row& r = list->rows[i];
        std::cout << std::left
                  << std::setw(5)  << (i + 1)
                  << std::setw(14) << r.fields[STU_COL_ROLL]
                  << std::setw(22) << r.fields[STU_COL_NAME]
                  << std::setw(8)  << r.fields[STU_COL_DEPT]
                  << std::setw(8)  << r.fields[STU_COL_CGPA]
                  << std::setw(10) << r.fields[STU_COL_STATUS]
                  << "\n";
    }
    std::cout << std::string(65, '-') << "\n";
    std::cout << "  Total: " << list->count << " record(s)\n";
}
