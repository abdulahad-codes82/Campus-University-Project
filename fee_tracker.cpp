// fee_tracker.cpp
// Campus Analytics Engine - M6: Fee Tracker
// Record payments, compute late fines, generate receipts, list defaulters.
//
// DATE ARITHMETIC — NO <ctime>:
//   All date math done by converting DD-MM-YYYY to a raw "total days since
//   a fixed epoch" using a manual month-length array and a Gregorian leap-year
//   formula, then subtracting the two counts.
//
// SORTING: bubble sort on DefaulterList — NO STL sort().
// Depends on: filehandler, student_ops

#include "fee_tracker.h"
#include "filehandler.h"
#include "student_ops.h"
#include <iostream>
#include <iomanip>

// =========================================================================
// Month lengths — index 1..12 (index 0 unused).
// Leap-year adjustment applied manually in dateToDays().
// =========================================================================
static const int MONTH_DAYS[13] = {
    0,   // [0] unused
    31,  // Jan
    28,  // Feb (leap handled separately)
    31,  // Mar
    30,  // Apr
    31,  // May
    30,  // Jun
    31,  // Jul
    31,  // Aug
    30,  // Sep
    31,  // Oct
    30,  // Nov
    31   // Dec
};

// =========================================================================
// isLeapYear — Gregorian rules, no <ctime>
// =========================================================================
static bool isLeapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

// =========================================================================
// parseDate
// Parses "DD-MM-YYYY" into integer day, month, year.
// Validates format (length, hyphens, digit positions) and calendar values.
// =========================================================================
bool parseDate(const char* dateStr, int* day, int* month, int* year) {
    // Must be exactly 10 chars: DD-MM-YYYY
    if (strLen(dateStr) != 10) return false;

    // Positions 2 and 5 must be hyphens
    if (dateStr[2] != '-' || dateStr[5] != '-') return false;

    // All other positions must be digits
    int digitPos[8] = {0,1,3,4,6,7,8,9};
    for (int i = 0; i < 8; i++) {
        char c = dateStr[digitPos[i]];
        if (c < '0' || c > '9') return false;
    }

    // Extract values manually (no atoi)
    *day   = (dateStr[0]-'0')*10 + (dateStr[1]-'0');
    *month = (dateStr[3]-'0')*10 + (dateStr[4]-'0');
    *year  = (dateStr[6]-'0')*1000 + (dateStr[7]-'0')*100
           + (dateStr[8]-'0')*10   + (dateStr[9]-'0');

    // Calendar validation
    if (*month < 1 || *month > 12) return false;
    if (*year  < 1900 || *year > 2100) return false;

    int maxDay = MONTH_DAYS[*month];
    if (*month == 2 && isLeapYear(*year)) maxDay = 29;
    if (*day < 1 || *day > maxDay) return false;

    return true;
}

// =========================================================================
// validateDate — thin wrapper used for input validation
// =========================================================================
bool validateDate(const char* dateStr) {
    int d, m, y;
    return parseDate(dateStr, &d, &m, &y);
}

// =========================================================================
// dateToDays (internal)
// Converts DD-MM-YYYY to a total day count from an arbitrary epoch.
// Algorithm:
//   total = years_contribution + months_contribution + day
// Years contribution: 365*y + leap-years-before-y
// Months contribution: sum of days in months 1..(m-1)
// Leap year count before year y: floor(y/4) - floor(y/100) + floor(y/400)
// =========================================================================
static long dateToDays(int d, int m, int y) {
    // Count leap years before this year (from year 1)
    long leaps = (y-1)/4 - (y-1)/100 + (y-1)/400;
    long total = (long)(y-1) * 365L + leaps;

    // Add days for completed months this year
    for (int i = 1; i < m; i++) {
        total += MONTH_DAYS[i];
        if (i == 2 && isLeapYear(y)) total += 1;
    }

    total += d;
    return total;
}

// =========================================================================
// daysBetween
// Returns |dateB - dateA| in days. Both must be valid DD-MM-YYYY strings.
// Positive if dateB is later than dateA.
// =========================================================================
long daysBetween(const char* dateA, const char* dateB) {
    int dA, mA, yA, dB, mB, yB;
    if (!parseDate(dateA, &dA, &mA, &yA)) return 0;
    if (!parseDate(dateB, &dB, &mB, &yB)) return 0;
    long daysA = dateToDays(dA, mA, yA);
    long daysB = dateToDays(dB, mB, yB);
    return daysB - daysA;   // positive = B is later
}

// =========================================================================
// parseFeeRow
// Converts a raw Row from fees.txt into a typed FeeRecord struct.
// =========================================================================
FeeRecord parseFeeRow(const Row& row) {
    FeeRecord rec;
    rec.amountDue  = 0.0;
    rec.amountPaid = 0.0;
    rec.balance    = 0.0;
    rec.lateFine   = 0.0;

    if (row.count < 6) {
        rec.roll[0] = '\0';
        return rec;
    }

    strCopy(rec.roll,       row.fields[FEE_COL_ROLL]);
    strCopy(rec.semester,   row.fields[FEE_COL_SEM]);
    rec.amountDue  = strToDouble(row.fields[FEE_COL_AMOUNT_DUE]);
    rec.amountPaid = strToDouble(row.fields[FEE_COL_AMOUNT_PAID]);
    strCopy(rec.dueDate,    row.fields[FEE_COL_DUE_DATE]);
    strCopy(rec.paidDate,   row.fields[FEE_COL_PAID_DATE]);
    rec.balance    = rec.amountDue - rec.amountPaid;
    return rec;
}

// =========================================================================
// computeLateFine
// Fine = 2% of amount_due per COMPLETE week overdue.
// If paidDate is "UNPAID", we use todayDate as the reference.
// daysBetween(dueDate, referenceDate) gives how many days late.
// completeWeeks = daysLate / 7  (integer division)
// fine = completeWeeks * 0.02 * amountDue
// =========================================================================
double computeLateFine(const FeeRecord& rec, const char* todayDate) {
    // Choose reference date: paid_date if paid, today if still unpaid
    const char* refDate = strEqual(rec.paidDate, "UNPAID")
                          ? todayDate
                          : rec.paidDate;

    long daysLate = daysBetween(rec.dueDate, refDate);
    if (daysLate <= 0) return 0.0;   // paid on time or early

    long completeWeeks = daysLate / 7;
    return completeWeeks * 0.02 * rec.amountDue;
}

// =========================================================================
// addFeeRecord
// Adds a new row to fees.txt. amount_paid starts at 0, paid_date = "UNPAID".
// Returns false if a record for this roll+semester already exists.
// =========================================================================
bool addFeeRecord(const char* roll, const char* semester,
                  double amountDue, const char* dueDate) {
    if (!validateDate(dueDate)) {
        std::cout << "[ERROR] Invalid due date format. Use DD-MM-YYYY.\n";
        return false;
    }

    static Table fees;
    readTXT(FEES_FILE, &fees);

    // Check for duplicate (same roll + semester)
    for (int r = 0; r < fees.rowCount; r++) {
        if (strEqual(fees.rows[r].fields[FEE_COL_ROLL], roll) &&
            strEqual(fees.rows[r].fields[FEE_COL_SEM],  semester)) {
            std::cout << "[ERROR] Fee record already exists for "
                      << roll << " " << semester << ".\n";
            return false;
        }
    }

    // Convert amountDue to string
    char dueBuf[32];
    int  dWh = (int)amountDue;
    int  dFr = (int)((amountDue - dWh) * 100.0 + 0.5);
    char wB[16], fB[8];
    intToStr(dWh, wB);
    if (dFr < 10) { fB[0]='0'; intToStr(dFr, fB+1); }
    else            intToStr(dFr, fB);
    int ci=0;
    for(int i=0;wB[i];i++) dueBuf[ci++]=wB[i];
    dueBuf[ci++]='.';
    for(int i=0;fB[i];i++) dueBuf[ci++]=fB[i];
    dueBuf[ci]='\0';

    Row row = makeRow(roll, semester, dueBuf, "0.00", dueDate, "UNPAID");
    appendTXT(FEES_FILE, row);
    return true;
}

// =========================================================================
// recordPayment
// Validates paid_date, finds the fee row, updates amount_paid and paid_date.
// =========================================================================
bool recordPayment(const char* roll, const char* semester,
                   double amountPaid, const char* paidDate) {
    if (!validateDate(paidDate)) {
        std::cout << "[ERROR] Invalid paid date. Use DD-MM-YYYY.\n";
        return false;
    }

    static Table fees;
    readTXT(FEES_FILE, &fees);

    // Linear search for matching row
    for (int r = 0; r < fees.rowCount; r++) {
        if (!strEqual(fees.rows[r].fields[FEE_COL_ROLL], roll))    continue;
        if (!strEqual(fees.rows[r].fields[FEE_COL_SEM],  semester)) continue;

        // Build paid amount string
        double existing = strToDouble(fees.rows[r].fields[FEE_COL_AMOUNT_PAID]);
        double newPaid  = existing + amountPaid;

        char paidBuf[32];
        int  pWh = (int)newPaid;
        int  pFr = (int)((newPaid - pWh) * 100.0 + 0.5);
        char wB[16], fB[8];
        intToStr(pWh, wB);
        if (pFr < 10) { fB[0]='0'; intToStr(pFr, fB+1); }
        else            intToStr(pFr, fB);
        int ci=0;
        for(int i=0;wB[i];i++) paidBuf[ci++]=wB[i];
        paidBuf[ci++]='.';
        for(int i=0;fB[i];i++) paidBuf[ci++]=fB[i];
        paidBuf[ci]='\0';

        strCopy(fees.rows[r].fields[FEE_COL_AMOUNT_PAID], paidBuf);
        strCopy(fees.rows[r].fields[FEE_COL_PAID_DATE],   paidDate);

        writeTXT(FEES_FILE, &fees);
        std::cout << "[OK] Payment of " << std::fixed << std::setprecision(2)
                  << amountPaid << " recorded for " << roll << " | " << semester << "\n";
        return true;
    }

    std::cout << "[ERROR] Fee record not found for " << roll
              << " | " << semester << "\n";
    return false;
}

// =========================================================================
// generateReceipt
// Prints a formatted receipt with borders using setw/setfill from <iomanip>.
// Shows: tuition breakdown, late fine, total due, paid, balance.
// =========================================================================
void generateReceipt(const char* roll, const char* semester,
                     const char* todayDate) {
    static Table fees;
    static Table students;
    readTXT(FEES_FILE,    &fees);
    readTXT(STUDENTS_FILE,&students);

    // Find fee record
    int fIdx = -1;
    for (int r = 0; r < fees.rowCount; r++) {
        if (strEqual(fees.rows[r].fields[FEE_COL_ROLL], roll) &&
            strEqual(fees.rows[r].fields[FEE_COL_SEM],  semester)) {
            fIdx = r; break;
        }
    }
    if (fIdx == -1) {
        std::cout << "[ERROR] No fee record found for "
                  << roll << " | " << semester << "\n";
        return;
    }

    FeeRecord rec = parseFeeRow(fees.rows[fIdx]);
    double    fine    = computeLateFine(rec, todayDate);
    double    totalDue = rec.amountDue + fine;
    double    balance  = totalDue - rec.amountPaid;

    // Look up student name
    int sIdx = findRow(&students, STU_COL_ROLL, roll);
    const char* name = (sIdx != -1)
                       ? students.rows[sIdx].fields[STU_COL_NAME]
                       : "(unknown)";

    const char* LINE = "====================================================";
    const char* THIN = "----------------------------------------------------";

    std::cout << "\n" << LINE << "\n";
    std::cout << "         CAMPUS ANALYTICS ENGINE\n";
    std::cout << "              FEE RECEIPT\n";
    std::cout << LINE << "\n";
    std::cout << std::left
              << "  Roll     : " << roll     << "\n"
              << "  Name     : " << name     << "\n"
              << "  Semester : " << semester << "\n"
              << "  Date     : " << todayDate << "\n";
    std::cout << THIN << "\n";

    // Amounts (right-aligned with setw)
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  " << std::left  << std::setw(30) << "Tuition Fee"
                      << std::right << std::setw(16) << rec.amountDue << "\n";

    if (fine > 0.0) {
        // Calculate weeks overdue for display
        const char* refDate = strEqual(rec.paidDate, "UNPAID")
                              ? todayDate : rec.paidDate;
        long daysLate     = daysBetween(rec.dueDate, refDate);
        long weeks        = daysLate / 7;
        std::cout << "  " << std::left  << std::setw(30) << "Late Fine (2%/week)"
                          << std::right << std::setw(16) << fine << "\n";
        std::cout << "  " << std::left  << std::setw(30) << "  Weeks overdue"
                          << std::right << std::setw(16) << weeks << "\n";
    }

    std::cout << THIN << "\n";
    std::cout << "  " << std::left  << std::setw(30) << "Total Due"
                      << std::right << std::setw(16) << totalDue << "\n";
    std::cout << "  " << std::left  << std::setw(30) << "Amount Paid"
                      << std::right << std::setw(16) << rec.amountPaid << "\n";
    std::cout << THIN << "\n";

    std::cout << "  " << std::left  << std::setw(30) << "Balance"
                      << std::right << std::setw(16) << balance << "\n";

    std::cout << LINE << "\n";
    std::cout << "  Due Date : " << rec.dueDate << "\n";
    std::cout << "  Paid Date: " << rec.paidDate << "\n";

    if (balance <= 0.0)
        std::cout << "  STATUS   : ** PAID IN FULL **\n";
    else
        std::cout << "  STATUS   : OUTSTANDING BALANCE\n";

    std::cout << LINE << "\n\n";
}

// =========================================================================
// getDefaulters
// Finds all fee records where (amountDue - amountPaid) > 0 AND today > dueDate.
// Computes lateFine for each.
// Sorts by outstanding balance DESCENDING using BUBBLE SORT (no STL).
// =========================================================================
void getDefaulters(DefaulterList* out, const char* todayDate) {
    out->count = 0;

    static Table fees;
    readTXT(FEES_FILE, &fees);

    for (int r = 0; r < fees.rowCount; r++) {
        FeeRecord rec = parseFeeRow(fees.rows[r]);
        if (rec.roll[0] == '\0') continue;

        // Balance must be positive (money still owed)
        if (rec.balance <= 0.0) continue;

        // Must be past due date
        long overdue = daysBetween(rec.dueDate, todayDate);
        if (overdue <= 0) continue;

        // Compute fine and store
        rec.lateFine = computeLateFine(rec, todayDate);

        if (out->count < MAX_DEFAULTERS) {
            out->entries[out->count++] = rec;
        }
    }

    // Bubble sort by balance DESCENDING (highest balance first)
    int n = out->count;
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (out->entries[j].balance < out->entries[j+1].balance) {
                FeeRecord tmp         = out->entries[j];
                out->entries[j]       = out->entries[j+1];
                out->entries[j+1]     = tmp;
            }
        }
    }
}

// =========================================================================
// printDefaulterReport
// =========================================================================
void printDefaulterReport(const DefaulterList* list) {
    std::cout << "\n";
    std::cout << std::string(74, '=') << "\n";
    std::cout << "  FEE DEFAULTER REPORT  (sorted by outstanding balance)\n";
    std::cout << std::string(74, '=') << "\n";

    if (list->count == 0) {
        std::cout << "  No fee defaulters found.\n";
        std::cout << std::string(74, '=') << "\n";
        return;
    }

    std::cout << std::left
              << std::setw(14) << "Roll"
              << std::setw(12) << "Semester"
              << std::setw(12) << "Amount Due"
              << std::setw(12) << "Paid"
              << std::setw(12) << "Balance"
              << std::setw(10) << "Late Fine"
              << "\n";
    std::cout << std::string(74, '-') << "\n";

    std::cout << std::fixed << std::setprecision(2);
    for (int i = 0; i < list->count; i++) {
        const FeeRecord& r = list->entries[i];
        std::cout << std::left
                  << std::setw(14) << r.roll
                  << std::setw(12) << r.semester
                  << std::setw(12) << r.amountDue
                  << std::setw(12) << r.amountPaid
                  << std::setw(12) << r.balance
                  << std::setw(10) << r.lateFine
                  << "\n";
    }
    std::cout << std::string(74, '=') << "\n";
    std::cout << "  Total defaulters: " << list->count << "\n\n";
}
