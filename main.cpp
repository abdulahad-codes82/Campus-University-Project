// main.cpp
// Campus Analytics Engine — Entry Point
// 3-level nested menu system. Calls all modules.
// No STL, no OOP, no <ctime>, no <algorithm>.

#include "filehandler.h"
#include "student_ops.h"
#include "course_ops.h"
#include "attendance.h"
#include "grades.h"
#include "fee_tracker.h"
#include "reports.h"

#include <iostream>
#include <iomanip>
#include <limits>

// =========================================================================
// Global tables — declared at file scope to avoid stack overflow.
// =========================================================================
static Table g_students;
static Table g_courses;
static Table g_enrollments;
static Table g_grades;

// =========================================================================
// Input helpers
// =========================================================================
static void printBanner() {
    std::cout << "\n";
    std::cout << "  ==============================================\n";
    std::cout << "     CAMPUS ANALYTICS ENGINE  v1.0\n";
    std::cout << "     BS Artificial Intelligence\n";
    std::cout << "     Programming Fundamentals Project\n";
    std::cout << "  ==============================================\n\n";
}

static void pausePrompt() {
    std::cout << "\n  Press ENTER to continue...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

static void readLine(char* buf, int len) {
    std::cin.getline(buf, len);
    if (buf[0] == '\0') std::cin.getline(buf, len);
}

static int readInt(int lo, int hi) {
    int v = lo - 1;
    while (v < lo || v > hi) {
        std::cout << "  Choice [" << lo << "-" << hi << "]: ";
        if (!(std::cin >> v)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            v = lo - 1;
            std::cout << "  [ERROR] Enter a number.\n";
        }
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return v;
}

static double readDouble(double lo, double hi) {
    double v = lo - 1.0;
    while (v < lo || v > hi) {
        std::cout << "  Value [" << lo << "-" << hi << "]: ";
        if (!(std::cin >> v)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            v = lo - 1.0;
            std::cout << "  [ERROR] Enter a number.\n";
        }
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return v;
}

// =========================================================================
// STUDENT SUB-MENU
// =========================================================================
static void menuStudents() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n  --- STUDENT MANAGEMENT ---\n";
        std::cout << "  1. Add Student\n";
        std::cout << "  2. Search by Roll\n";
        std::cout << "  3. Search by Name\n";
        std::cout << "  4. Update Student Field\n";
        std::cout << "  5. Soft-Delete Student\n";
        std::cout << "  6. List All Active Students\n";
        std::cout << "  0. Back\n";
        choice = readInt(0, 6);
        if (choice == 0) break;

        char roll[64]="", name[64]="", dept[32]="";
        double cgpa;

        switch (choice) {
            case 1:
                std::cout << "  Roll (BSAI-YY-XXX): "; readLine(roll, 64);
                std::cout << "  Name: ";                readLine(name, 64);
                std::cout << "  Dept: ";                readLine(dept, 32);
                std::cout << "  CGPA: ";                cgpa = readDouble(0.0,4.0);
                {
                    AddResult ar = addStudent(roll, name, dept, cgpa);
                    if      (ar == ADD_SUCCESS)        std::cout << "  [OK] Student added.\n";
                    else if (ar == ADD_INVALID_ROLL)   std::cout << "  [FAIL] Invalid roll. Use BSAI-YY-XXX.\n";
                    else if (ar == ADD_DUPLICATE_ROLL) std::cout << "  [FAIL] Roll already exists.\n";
                    else if (ar == ADD_INVALID_NAME)   std::cout << "  [FAIL] Name must not contain digits.\n";
                    else                               std::cout << "  [FAIL] CGPA must be 0.0-4.0.\n";
                }
                break;
            case 2:
                std::cout << "  Roll: "; readLine(roll, 64);
                loadStudents(&g_students);
                {
                    int idx = searchByRoll(&g_students, roll);
                    if (idx==-1) std::cout << "  Not found.\n";
                    else { std::cout << "  Found: "; printRow(g_students.rows[idx]); }
                }
                break;
            case 3:
                std::cout << "  Name substring: "; readLine(name, 64);
                loadStudents(&g_students);
                {
                    ResultList res; res.count=0;
                    searchByName(&g_students, name, &res);
                    if (res.count==0) std::cout << "  No matches.\n";
                    else printStudentTable(&res);
                }
                break;
            case 4:
                std::cout << "  Roll: "; readLine(roll, 64);
                std::cout << "  Field: 1=Name  2=Dept  3=CGPA\n";
                {
                    int f = readInt(1,3);
                    int col = (f==1)?STU_COL_NAME:(f==2)?STU_COL_DEPT:STU_COL_CGPA;
                    char val[64]="";
                    std::cout << "  New value: "; readLine(val,64);
                    if (updateStudent(roll,col,val)) std::cout << "  [OK] Updated.\n";
                }
                break;
            case 5:
                std::cout << "  Roll: "; readLine(roll, 64);
                if (softDelete(roll)) std::cout << "  [OK] Marked inactive.\n";
                break;
            case 6:
                loadStudents(&g_students);
                {
                    ResultList res; res.count=0;
                    listActiveStudents(&g_students, &res);
                    printStudentTable(&res);
                }
                break;
        }
        pausePrompt();
    }
}

// =========================================================================
// COURSE SUB-MENU
// =========================================================================
static void menuCourses() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n  --- COURSE MANAGEMENT ---\n";
        std::cout << "  1. Add Course\n";
        std::cout << "  2. Enroll Student\n";
        std::cout << "  3. Drop Course\n";
        std::cout << "  4. List Enrolled Students\n";
        std::cout << "  5. View All Courses\n";
        std::cout << "  6. Check Credit Load\n";
        std::cout << "  0. Back\n";
        choice = readInt(0, 6);
        if (choice == 0) break;

        char roll[64]="", code[32]="", title[64]="", prereq[32]="", semester[32]="";
        int credits, seats;

        switch (choice) {
            case 1:
                std::cout << "  Code:    "; readLine(code,   32);
                std::cout << "  Title:   "; readLine(title,  64);
                std::cout << "  Credits: "; credits = readInt(1,6);
                std::cout << "  Seats:   "; seats   = readInt(1,200);
                std::cout << "  Prereq (or NONE): "; readLine(prereq,32);
                if (addCourse(code,title,credits,seats,prereq))
                    std::cout << "  [OK] Course added.\n";
                break;
            case 2:
                std::cout << "  Roll:     "; readLine(roll,     64);
                std::cout << "  Course:   "; readLine(code,     32);
                std::cout << "  Semester: "; readLine(semester, 32);
                printEnrollResult(enrollStudent(roll,code,semester));
                break;
            case 3:
                std::cout << "  Roll:     "; readLine(roll,     64);
                std::cout << "  Course:   "; readLine(code,     32);
                std::cout << "  Semester: "; readLine(semester, 32);
                printDropResult(dropCourse(roll,code,semester));
                break;
            case 4:
                std::cout << "  Course:   "; readLine(code,     32);
                std::cout << "  Semester: "; readLine(semester, 32);
                readTXT(ENROLLMENTS_FILE, &g_enrollments);
                loadStudents(&g_students);
                {
                    ResultList res; res.count=0;
                    listEnrolledStudents(code,semester,&g_enrollments,&g_students,&res);
                    printEnrollmentList(&res);
                }
                break;
            case 5:
                readTXT(COURSES_FILE, &g_courses);
                printCourseTable(&g_courses);
                break;
            case 6:
                std::cout << "  Roll:     "; readLine(roll,     64);
                std::cout << "  Semester: "; readLine(semester, 32);
                readTXT(ENROLLMENTS_FILE, &g_enrollments);
                readTXT(COURSES_FILE,     &g_courses);
                std::cout << "  Credit load: "
                          << getCreditLoad(roll,semester,&g_enrollments,&g_courses)
                          << " hrs\n";
                break;
        }
        pausePrompt();
    }
}

// =========================================================================
// ATTENDANCE SUB-MENU
// =========================================================================
static void menuAttendance() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n  --- ATTENDANCE ---\n";
        std::cout << "  1. Mark Attendance\n";
        std::cout << "  2. View Attendance %\n";
        std::cout << "  3. Shortage List (<75%)\n";
        std::cout << "  4. Undo Last Session\n";
        std::cout << "  5. Print Daily Sheet\n";
        std::cout << "  0. Back\n";
        choice = readInt(0, 5);
        if (choice == 0) break;

        char roll[64]="", code[32]="", date[16]="", semester[32]="";

        switch (choice) {
            case 1:
                std::cout << "  Course:   "; readLine(code,     32);
                std::cout << "  Semester: "; readLine(semester, 32);
                std::cout << "  Date (DD-MM-YYYY): "; readLine(date, 16);
                markAttendance(code, semester, date);
                break;
            case 2:
                std::cout << "  Roll:   "; readLine(roll, 64);
                std::cout << "  Course: "; readLine(code, 32);
                {
                    AttendanceStats s = getAttendancePct(roll, code);
                    std::cout << std::fixed << std::setprecision(1);
                    std::cout << "  Sessions=" << s.totalSessions
                              << "  P=" << s.present
                              << "  L=" << s.late
                              << "  A=" << s.absent
                              << "  Pct=" << s.percentage << "%\n";
                }
                break;
            case 3:
                {
                    ShortageList sl; sl.count=0;
                    getShortageList(&sl);
                    printShortageReport(&sl);
                }
                break;
            case 4:
                undoLastSession();
                break;
            case 5:
                std::cout << "  Course: "; readLine(code, 32);
                std::cout << "  Date (DD-MM-YYYY): "; readLine(date, 16);
                printDailySheet(code, date);
                break;
        }
        pausePrompt();
    }
}

// =========================================================================
// GRADES SUB-MENU
// =========================================================================
static void menuGrades() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n  --- GRADES ---\n";
        std::cout << "  1. Enter Marks\n";
        std::cout << "  2. View Student Grades\n";
        std::cout << "  3. Class Statistics\n";
        std::cout << "  4. Apply Attendance Penalty\n";
        std::cout << "  0. Back\n";
        choice = readInt(0, 4);
        if (choice == 0) break;

        char roll[64]="", code[32]="", semester[32]="";

        switch (choice) {
            case 1:
                std::cout << "  Roll:     "; readLine(roll,     64);
                std::cout << "  Course:   "; readLine(code,     32);
                std::cout << "  Semester: "; readLine(semester, 32);
                enterMarks(roll, code, semester);
                break;
            case 2:
                std::cout << "  Roll:     "; readLine(roll,     64);
                std::cout << "  Semester: "; readLine(semester, 32);
                readTXT(GRADES_FILE,  &g_grades);
                readTXT(COURSES_FILE, &g_courses);
                printStudentGrades(roll, semester, &g_grades, &g_courses);
                break;
            case 3:
                std::cout << "  Course:   "; readLine(code,     32);
                std::cout << "  Semester: "; readLine(semester, 32);
                readTXT(GRADES_FILE, &g_grades);
                printClassStats(code, semester, &g_grades);
                break;
            case 4:
                std::cout << "  Roll:     "; readLine(roll,     64);
                std::cout << "  Course:   "; readLine(code,     32);
                std::cout << "  Semester: "; readLine(semester, 32);
                applyAttendancePenalty(roll, code, semester);
                break;
        }
        pausePrompt();
    }
}

// =========================================================================
// FEES SUB-MENU
// =========================================================================
static void menuFees() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n  --- FEE TRACKER ---\n";
        std::cout << "  1. Add Fee Record\n";
        std::cout << "  2. Record Payment\n";
        std::cout << "  3. Generate Receipt\n";
        std::cout << "  4. View Defaulters\n";
        std::cout << "  0. Back\n";
        choice = readInt(0, 4);
        if (choice == 0) break;

        char roll[64]="", semester[32]="", date[16]="";
        double amount;

        switch (choice) {
            case 1:
                std::cout << "  Roll:       "; readLine(roll,     64);
                std::cout << "  Semester:   "; readLine(semester, 32);
                std::cout << "  Amount Due: "; amount = readDouble(0.0,1000000.0);
                std::cout << "  Due Date (DD-MM-YYYY): "; readLine(date, 16);
                addFeeRecord(roll, semester, amount, date);
                break;
            case 2:
                std::cout << "  Roll:        "; readLine(roll,     64);
                std::cout << "  Semester:    "; readLine(semester, 32);
                std::cout << "  Amount Paid: "; amount = readDouble(0.0,1000000.0);
                std::cout << "  Paid Date (DD-MM-YYYY): "; readLine(date, 16);
                recordPayment(roll, semester, amount, date);
                break;
            case 3:
                std::cout << "  Roll:     "; readLine(roll,     64);
                std::cout << "  Semester: "; readLine(semester, 32);
                std::cout << "  Today (DD-MM-YYYY): "; readLine(date, 16);
                generateReceipt(roll, semester, date);
                break;
            case 4:
                std::cout << "  Today (DD-MM-YYYY): "; readLine(date, 16);
                {
                    DefaulterList dl; dl.count=0;
                    getDefaulters(&dl, date);
                    printDefaulterReport(&dl);
                }
                break;
        }
        pausePrompt();
    }
}

// =========================================================================
// REPORTS SUB-MENU
// =========================================================================
static void menuReports() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n  --- REPORTS ---\n";
        std::cout << "  1. Merit List\n";
        std::cout << "  2. Attendance Defaulters\n";
        std::cout << "  3. Fee Defaulters\n";
        std::cout << "  4. Semester Result Sheet\n";
        std::cout << "  5. Department Summary\n";
        std::cout << "  6. Export Report to File\n";
        std::cout << "  0. Back\n";
        choice = readInt(0, 6);
        if (choice == 0) break;

        char semester[32]="", date[16]="";

        switch (choice) {
            case 1: printMeritList(); break;
            case 2: printAttendanceDefaulters(); break;
            case 3:
                std::cout << "  Today (DD-MM-YYYY): "; readLine(date, 16);
                printFeeDefaulters(date);
                break;
            case 4:
                std::cout << "  Semester: "; readLine(semester, 32);
                std::cout << "  Today:    "; readLine(date, 16);
                printSemesterResult(semester, date);
                break;
            case 5: printDepartmentSummary(); break;
            case 6: {
                std::cout << "  1=Merit  2=AttDefault  3=FeeDefault"
                             "  4=SemResult  5=DeptSummary\n";
                int rt = readInt(1,5);
                std::cout << "  Semester: "; readLine(semester, 32);
                std::cout << "  Today:    "; readLine(date,     16);
                exportReportToFile((ReportType)rt, semester, date);
                break;
            }
        }
        pausePrompt();
    }
}

// =========================================================================
// MAIN MENU  (Level 1)
// =========================================================================
static void mainMenu() {
    int choice = -1;
    while (choice != 0) {
        printBanner();
        std::cout << "  1. Student Management\n";
        std::cout << "  2. Course Management\n";
        std::cout << "  3. Attendance\n";
        std::cout << "  4. Grades\n";
        std::cout << "  5. Fee Tracker\n";
        std::cout << "  6. Reports\n";
        std::cout << "  0. Exit\n";
        choice = readInt(0, 6);

        switch (choice) {
            case 1: menuStudents();   break;
            case 2: menuCourses();    break;
            case 3: menuAttendance(); break;
            case 4: menuGrades();     break;
            case 5: menuFees();       break;
            case 6: menuReports();    break;
            case 0: std::cout << "\n  Goodbye!\n\n"; break;
        }
    }
}

// =========================================================================
// main()
// =========================================================================
int main() {
    mainMenu();
    return 0;
}
