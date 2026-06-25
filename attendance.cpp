// attendance.cpp
// Campus Analytics Engine - M4: Attendance
// Mark P/A/L, compute percentage, flag <75% shortage, undo last session.
// No STL, no <algorithm>, no <ctime>. Manual accumulator loops throughout.
// Depends on: filehandler, course_ops

#include "attendance.h"
#include "course_ops.h"
#include "student_ops.h"
#include "filehandler.h"
#include <iostream>
#include <iomanip>

// =========================================================================
// Module-level backup (static — lives for the whole program run).
// Holds a snapshot of attendance_log BEFORE the most recent markAttendance
// call. undoLastSession() restores from here.
// =========================================================================
static SessionBackup g_backup = { {}, 0, false };

// =========================================================================
// Internal helper: does this (roll, course, date) triple already exist
// in the attendance log? Prevents double-marking for the same session.
// =========================================================================
static bool sessionAlreadyMarked(const Table* att,
                                  const char* roll,
                                  const char* course,
                                  const char* date) {
    for (int r = 0; r < att->rowCount; r++) {
        if (strEqual(att->rows[r].fields[ATT_COL_ROLL],   roll)   &&
            strEqual(att->rows[r].fields[ATT_COL_COURSE], course) &&
            strEqual(att->rows[r].fields[ATT_COL_DATE],   date)) {
            return true;
        }
    }
    return false;
}

// =========================================================================
// Internal helper: validate that a status string is exactly "P", "A", or "L".
// =========================================================================
static bool validStatus(const char* s) {
    if (s[0] == '\0' || s[1] != '\0') return false;   // must be 1 char
    return (s[0] == 'P' || s[0] == 'A' || s[0] == 'L');
}

// =========================================================================
// markAttendance
// 1. Load enrollments + students to get the enrolled list for this course.
// 2. Snapshot current attendance_log into g_backup.
// 3. For each enrolled student, prompt P/A/L (loop until valid input).
// 4. Append each new row to attendance_log.txt.
// =========================================================================
void markAttendance(const char* courseCode, const char* semester,
                    const char* date) {
    // Static tables — no stack overflow
    static Table enrollments;
    static Table students;
    static Table attendance;

    readTXT(ENROLLMENTS_FILE, &enrollments);
    readTXT(STUDENTS_FILE,    &students);
    readTXT(ATTENDANCE_FILE,  &attendance);

    // Build list of enrolled students for this course+semester
    ResultList enrolled;
    listEnrolledStudents(courseCode, semester, &enrollments, &students, &enrolled);

    if (enrolled.count == 0) {
        std::cout << "[INFO] No students enrolled in " << courseCode
                  << " for semester " << semester << ".\n";
        return;
    }

    // --- Take a backup snapshot BEFORE writing new rows ---
    g_backup.rowCount = 0;
    g_backup.valid    = true;
    int cap = (attendance.rowCount < MAX_BACKUP_ROWS)
              ? attendance.rowCount : MAX_BACKUP_ROWS;
    for (int r = 0; r < cap; r++) {
        g_backup.rows[g_backup.rowCount++] = attendance.rows[r];
    }

    // --- Mark attendance for each student ---
    std::cout << "\n--- Attendance: " << courseCode
              << " | " << semester << " | " << date << " ---\n";

    int marked = 0;
    for (int i = 0; i < enrolled.count; i++) {
        const char* roll = enrolled.rows[i].fields[STU_COL_ROLL];
        const char* name = enrolled.rows[i].fields[STU_COL_NAME];

        // Skip if already marked for this session
        if (sessionAlreadyMarked(&attendance, roll, courseCode, date)) {
            std::cout << "  [SKIP] " << roll << " " << name
                      << " — already marked for this date.\n";
            continue;
        }

        char status[8] = "";
        while (!validStatus(status)) {
            std::cout << "  " << std::left << std::setw(14) << roll
                      << std::setw(22) << name
                      << "[P/A/L]: ";
            std::cin >> status;
            // Force uppercase
            if (status[0] >= 'a' && status[0] <= 'z')
                status[0] = status[0] - 'a' + 'A';
            if (!validStatus(status))
                std::cout << "  [ERROR] Enter P, A, or L only.\n";
        }

        Row row = makeRow(roll, courseCode, date, status);
        appendTXT(ATTENDANCE_FILE, row);
        marked++;
    }

    std::cout << "[OK] Attendance marked for " << marked << " student(s).\n";
}

// =========================================================================
// getAttendancePct
// Scans attendance_log for all rows matching roll + courseCode.
// Counts P, A, L using an accumulator loop.
// Formula: (present + 0.5 * late) / totalSessions * 100.0
// =========================================================================
AttendanceStats getAttendancePct(const char* roll, const char* courseCode) {
    AttendanceStats stats;
    strCopy(stats.roll,       roll);
    strCopy(stats.courseCode, courseCode);
    stats.totalSessions = 0;
    stats.present       = 0;
    stats.late          = 0;
    stats.absent        = 0;
    stats.percentage    = 0.0;

    static Table attendance;
    readTXT(ATTENDANCE_FILE, &attendance);

    // Accumulator loop — no algorithm library
    for (int r = 0; r < attendance.rowCount; r++) {
        if (!strEqual(attendance.rows[r].fields[ATT_COL_ROLL],   roll))       continue;
        if (!strEqual(attendance.rows[r].fields[ATT_COL_COURSE], courseCode)) continue;

        stats.totalSessions++;
        const char* s = attendance.rows[r].fields[ATT_COL_STATUS];
        if (s[0] == 'P') stats.present++;
        else if (s[0] == 'L') stats.late++;
        else stats.absent++;
    }

    if (stats.totalSessions > 0) {
        stats.percentage = (stats.present + 0.5 * stats.late)
                           / stats.totalSessions * 100.0;
    }
    return stats;
}

// =========================================================================
// getShortageList
// Steps:
//  1. Scan attendance_log to collect all unique (roll, course) pairs.
//  2. For each unique pair call getAttendancePct.
//  3. Add to ShortageList if percentage < 75.0.
//
// Uniqueness check uses a manual parallel-array tracker (no set/map).
// =========================================================================
void getShortageList(ShortageList* out) {
    out->count = 0;

    static Table attendance;
    readTXT(ATTENDANCE_FILE, &attendance);

    // Track unique (roll, course) pairs seen so far
    const int MAX_PAIRS = 500;
    char seenRoll  [MAX_PAIRS][MAX_FIELD_LEN];
    char seenCourse[MAX_PAIRS][MAX_FIELD_LEN];
    int  seenCount = 0;

    for (int r = 0; r < attendance.rowCount; r++) {
        const char* roll   = attendance.rows[r].fields[ATT_COL_ROLL];
        const char* course = attendance.rows[r].fields[ATT_COL_COURSE];

        // Check if this pair has already been processed
        bool found = false;
        for (int k = 0; k < seenCount; k++) {
            if (strEqual(seenRoll[k], roll) && strEqual(seenCourse[k], course)) {
                found = true;
                break;
            }
        }
        if (found) continue;

        // New pair — record it
        if (seenCount < MAX_PAIRS) {
            strCopy(seenRoll[seenCount],   roll);
            strCopy(seenCourse[seenCount], course);
            seenCount++;
        }

        // Compute attendance for this pair
        AttendanceStats stats = getAttendancePct(roll, course);

        if (stats.percentage < 75.0 && out->count < MAX_SHORTAGE) {
            out->entries[out->count++] = stats;
        }
    }
}

// =========================================================================
// undoLastSession
// Restores attendance_log.txt from the g_backup snapshot.
// Returns false if no backup exists.
// =========================================================================
bool undoLastSession() {
    if (!g_backup.valid) {
        std::cout << "[INFO] No session backup available to undo.\n";
        return false;
    }

    // Rebuild a Table from the backup rows and rewrite the file
    static Table restored;
    // Set the correct header
    restored.header = makeRow("roll", "course_code", "date", "status");
    restored.rowCount = 0;

    for (int r = 0; r < g_backup.rowCount; r++) {
        if (restored.rowCount < MAX_ROWS)
            restored.rows[restored.rowCount++] = g_backup.rows[r];
    }

    writeTXT(ATTENDANCE_FILE, &restored);

    // Invalidate backup after use (one undo only)
    g_backup.valid = false;
    std::cout << "[OK] Last session undone. attendance_log.txt restored to "
              << g_backup.rowCount << " rows.\n";
    return true;
}

// =========================================================================
// printDailySheet
// Formatted table: all rows in attendance_log for courseCode + date.
// Shows roll, name (joined from students.txt), and status.
// =========================================================================
void printDailySheet(const char* courseCode, const char* date) {
    static Table attendance;
    static Table students;
    readTXT(ATTENDANCE_FILE, &attendance);
    readTXT(STUDENTS_FILE,   &students);

    std::cout << "\n";
    std::cout << std::string(60, '=') << "\n";
    std::cout << "  Daily Attendance Sheet\n";
    std::cout << "  Course : " << courseCode << "\n";
    std::cout << "  Date   : " << date << "\n";
    std::cout << std::string(60, '=') << "\n";
    std::cout << std::left
              << std::setw(5)  << "#"
              << std::setw(14) << "Roll"
              << std::setw(24) << "Name"
              << std::setw(8)  << "Status"
              << "\n";
    std::cout << std::string(60, '-') << "\n";

    int count = 0;
    for (int r = 0; r < attendance.rowCount; r++) {
        if (!strEqual(attendance.rows[r].fields[ATT_COL_COURSE], courseCode)) continue;
        if (!strEqual(attendance.rows[r].fields[ATT_COL_DATE],   date))       continue;

        const char* roll = attendance.rows[r].fields[ATT_COL_ROLL];
        const char* stat = attendance.rows[r].fields[ATT_COL_STATUS];

        // Look up student name
        int sIdx = findRow(&students, STU_COL_ROLL, roll);
        const char* name = (sIdx != -1)
                           ? students.rows[sIdx].fields[STU_COL_NAME]
                           : "(unknown)";

        count++;
        std::cout << std::left
                  << std::setw(5)  << count
                  << std::setw(14) << roll
                  << std::setw(24) << name
                  << std::setw(8)  << stat
                  << "\n";
    }

    if (count == 0)
        std::cout << "  (no attendance records for this date)\n";

    std::cout << std::string(60, '=') << "\n";
    std::cout << "  Total recorded: " << count << "\n\n";
}

// =========================================================================
// printShortageReport
// =========================================================================
void printShortageReport(const ShortageList* list) {
    std::cout << "\n";
    std::cout << std::string(70, '=') << "\n";
    std::cout << "  ATTENDANCE SHORTAGE REPORT  (threshold: 75%)\n";
    std::cout << std::string(70, '=') << "\n";

    if (list->count == 0) {
        std::cout << "  No students below 75% threshold.\n";
        std::cout << std::string(70, '=') << "\n";
        return;
    }

    std::cout << std::left
              << std::setw(14) << "Roll"
              << std::setw(12) << "Course"
              << std::setw(8)  << "Total"
              << std::setw(8)  << "P"
              << std::setw(8)  << "L"
              << std::setw(8)  << "A"
              << std::setw(10) << "Pct%"
              << "\n";
    std::cout << std::string(70, '-') << "\n";

    for (int i = 0; i < list->count; i++) {
        const AttendanceStats& s = list->entries[i];
        std::cout << std::left
                  << std::setw(14) << s.roll
                  << std::setw(12) << s.courseCode
                  << std::setw(8)  << s.totalSessions
                  << std::setw(8)  << s.present
                  << std::setw(8)  << s.late
                  << std::setw(8)  << s.absent
                  << std::fixed    << std::setprecision(1)
                  << std::setw(10) << s.percentage
                  << "\n";
    }
    std::cout << std::string(70, '=') << "\n";
    std::cout << "  Total defaulters: " << list->count << "\n\n";
}
