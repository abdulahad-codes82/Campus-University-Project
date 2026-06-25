#ifndef ATTENDANCE_H
#define ATTENDANCE_H

#include "filehandler.h"
#include "course_ops.h"

// -------------------------------------------------------------------------
// Column indices for attendance_log.txt
// Header: roll, course_code, date, status
// -------------------------------------------------------------------------
const int ATT_COL_ROLL   = 0;
const int ATT_COL_COURSE = 1;
const int ATT_COL_DATE   = 2;
const int ATT_COL_STATUS = 3;    // "P", "A", or "L"

const char ATTENDANCE_FILE[] = "attendance_log.txt";

// -------------------------------------------------------------------------
// AttendanceStats: per-student summary returned by getAttendancePct()
// -------------------------------------------------------------------------
struct AttendanceStats {
    char   roll[MAX_FIELD_LEN];
    char   courseCode[MAX_FIELD_LEN];
    int    totalSessions;
    int    present;       // "P" rows
    int    late;          // "L" rows
    int    absent;        // "A" rows
    double percentage;    // (present + 0.5 * late) / total * 100.0
};

// -------------------------------------------------------------------------
// ShortageList: students with attendance < 75%
// -------------------------------------------------------------------------
const int MAX_SHORTAGE = 500;
struct ShortageList {
    AttendanceStats entries[MAX_SHORTAGE];
    int count;
};

// -------------------------------------------------------------------------
// SessionBackup: snapshot of attendance_log before a session is written.
// Used by undoLastSession(). Stored in a static global inside attendance.cpp.
// -------------------------------------------------------------------------
const int MAX_BACKUP_ROWS = 500;
struct SessionBackup {
    Row  rows[MAX_BACKUP_ROWS];
    int  rowCount;
    bool valid;     // false = no backup exists yet
};

// =========================================================================
// Public API
// =========================================================================

// Mark attendance for all enrolled students in courseCode on a given date.
// For each student prints roll+name, prompts "P / A / L", validates input.
// Saves a snapshot of the CURRENT attendance_log before writing new rows
// (enables undoLastSession).
// Appends new rows to attendance_log.txt.
void markAttendance(const char* courseCode, const char* semester,
                    const char* date);

// Compute attendance percentage for one student in one course.
// Formula: (present + 0.5 * late) / totalSessions * 100.0
// Returns AttendanceStats struct (percentage = 0.0 if no sessions).
AttendanceStats getAttendancePct(const char* roll, const char* courseCode);

// Fill ShortageList with all (roll, course) pairs whose attendance < 75%.
// Scans attendance_log, groups by (roll, course), calls getAttendancePct.
void getShortageList(ShortageList* out);

// Undo the last markAttendance session by restoring the backup snapshot.
// Rewrites attendance_log.txt with the pre-session rows.
// Returns false if no backup exists.
bool undoLastSession();

// Print a daily attendance sheet: formatted table of all enrolled students
// and their recorded status for a specific date and course.
void printDailySheet(const char* courseCode, const char* date);

// Print a formatted shortage report.
void printShortageReport(const ShortageList* list);

#endif // ATTENDANCE_H
