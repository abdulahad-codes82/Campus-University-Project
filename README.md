# Campus Analytics Engine
**BS Artificial Intelligence — Programming Fundamentals Project**

A multi-file, menu-driven data analytics system for a fictional university campus.  
Manages student records, course enrollments, attendance, grades, and fee transactions.

---

## Build & Run

```bash
g++ -std=c++11 -o campus_engine \
    main.cpp filehandler.cpp student_ops.cpp course_ops.cpp \
    attendance.cpp grades.cpp fee_tracker.cpp reports.cpp

./campus_engine
```

**Requirements:** g++ with C++11 support. No external libraries.

---

## Features

| Module | What it does |
|--------|-------------|
| M1 filehandler | Character-by-character CSV parser, quoted-field support, linear search |
| M2 student_ops | Roll validation (BSAI-YY-XXX), selection sort, soft-delete |
| M3 course_ops  | Enrollment with 6-check guard, credit load, prerequisite check |
| M4 attendance  | P/A/L marking, attendance %, shortage list, undo last session |
| M5 grades      | bestThreeOfFive (no sort), weighted totals, GPA, attendance penalty |
| M6 fee_tracker | Manual date arithmetic (no ctime), late fines, receipts, defaulters |
| M7 reports     | Merit list, defaulter reports, semester result sheet, export to file |

---

## Data Files (auto-created on first run)

| File | Columns |
|------|---------|
| `students.txt` | roll, name, dept, cgpa, status |
| `courses.txt` | code, title, credits, seats, prereq |
| `enrollments.txt` | roll, course_code, semester, status |
| `attendance_log.txt` | roll, course_code, date, status |
| `fees.txt` | roll, semester, amount_due, amount_paid, due_date, paid_date |

---

## Sample Run

```
  ==============================================
     CAMPUS ANALYTICS ENGINE  v1.0
     BS Artificial Intelligence
     Programming Fundamentals Project
  ==============================================

  1. Student Management
  2. Course Management
  3. Attendance
  4. Grades
  5. Fee Tracker
  6. Reports
  0. Exit
  Choice [0-6]:
```

**Add a student:**
```
Choice: 1 → 1
Roll (BSAI-YY-XXX): BSAI-24-001
Name: Ali Khan
Dept: AI
CGPA: 3.80
[OK] Student added.
```

**Enroll in a course:**
```
Choice: 2 → 2
Roll: BSAI-24-001  Course: CS101  Semester: FA2024
[OK] Enrollment successful.
```

**Generate a fee receipt:**
```
Choice: 5 → 3
====================================================
         CAMPUS ANALYTICS ENGINE
              FEE RECEIPT
====================================================
  Roll     : BSAI-24-001
  Tuition Fee                           50000.00
  Late Fine (2%/week)                    2000.00
  Total Due                             52000.00
====================================================
```

---

## Strict Rules Followed

- **No `#include <algorithm>`** — all sorting is manual (selection sort / bubble sort)
- **No `<map>` / `<set>`** — grouping done with parallel arrays and nested loops  
- **No `class`** — only `struct` used throughout
- **No `<ctime>`** — date arithmetic uses manual month-length array and Gregorian leap-year formula
- **No hardcoded data** — all records loaded from / saved to `.txt` files
- **No monolithic file** — logic split across 8 `.cpp` files with 7 `.h` headers

---

## Project Structure

```
campus_analytics_engine/
├── main.cpp              # Entry point, 3-level nested menu
├── filehandler.h/.cpp    # M1: All file I/O
├── student_ops.h/.cpp    # M2: Student CRUD
├── course_ops.h/.cpp     # M3: Enrollment logic
├── attendance.h/.cpp     # M4: Attendance tracking
├── grades.h/.cpp         # M5: Marks and GPA
├── fee_tracker.h/.cpp    # M6: Payments and fines
├── reports.h/.cpp        # M7: Formatted reports
├── students.txt
├── courses.txt
├── enrollments.txt
├── attendance_log.txt
├── fees.txt
└── grades.txt
```
