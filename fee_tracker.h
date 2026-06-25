#ifndef FEE_TRACKER_H
#define FEE_TRACKER_H

#include "filehandler.h"
#include "student_ops.h"

// -------------------------------------------------------------------------
// fees.txt column indices
// Header: roll, semester, amount_due, amount_paid, due_date, paid_date
// Dates stored as DD-MM-YYYY strings
// -------------------------------------------------------------------------
const int FEE_COL_ROLL       = 0;
const int FEE_COL_SEM        = 1;
const int FEE_COL_AMOUNT_DUE = 2;
const int FEE_COL_AMOUNT_PAID= 3;
const int FEE_COL_DUE_DATE   = 4;
const int FEE_COL_PAID_DATE  = 5;

const char FEES_FILE[] = "fees.txt";

// -------------------------------------------------------------------------
// FeeRecord: parsed representation of one fees.txt row
// -------------------------------------------------------------------------
struct FeeRecord {
    char   roll[MAX_FIELD_LEN];
    char   semester[MAX_FIELD_LEN];
    double amountDue;
    double amountPaid;
    char   dueDate[MAX_FIELD_LEN];    // DD-MM-YYYY
    char   paidDate[MAX_FIELD_LEN];   // DD-MM-YYYY or "UNPAID"
    double balance;                   // amountDue - amountPaid
    double lateFine;                  // computed by computeLateFine
};

// -------------------------------------------------------------------------
// DefaulterList: students with balance > 0 past due date
// -------------------------------------------------------------------------
const int MAX_DEFAULTERS = 500;
struct DefaulterList {
    FeeRecord entries[MAX_DEFAULTERS];
    int       count;
};

// =========================================================================
// Public API
// =========================================================================

// Add a new fee record for a student-semester (or update existing).
// Validates date format DD-MM-YYYY with manual string checks.
bool addFeeRecord(const char* roll, const char* semester,
                  double amountDue, const char* dueDate);

// Record a payment against an existing fee record.
// Validates paid_date format. Updates amount_paid and paid_date in fees.txt.
// Returns false if record not found or date invalid.
bool recordPayment(const char* roll, const char* semester,
                   double amountPaid, const char* paidDate);

// Convert DD-MM-YYYY string to an absolute day count (manual arithmetic).
// Uses a hand-built month-length array. No <ctime>.
// Returns total days from year 0 (for difference calculations).
long daysBetween(const char* dateA, const char* dateB);

// Parse a DD-MM-YYYY string into day, month, year integers.
// Returns false if format is invalid.
bool parseDate(const char* dateStr, int* day, int* month, int* year);

// Validate a date string: correct format, real calendar values.
bool validateDate(const char* dateStr);

// Compute the late fine for a fee record.
// Gets due_date and paid_date from fees.txt.
// Fine = 2% of amount_due per complete week overdue.
// If paid_date is "UNPAID", uses a reference date passed in.
double computeLateFine(const FeeRecord& rec, const char* todayDate);

// Fill a FeeRecord struct from a fees.txt Row.
FeeRecord parseFeeRow(const Row& row);

// Print a formatted receipt for a student-semester.
// Shows tuition breakdown, late fine, total due, paid, balance.
// Uses setw/setfill from <iomanip>.
void generateReceipt(const char* roll, const char* semester,
                     const char* todayDate);

// Fill DefaulterList: students with balance > 0 past due date.
// Sorted by outstanding amount descending using BUBBLE SORT.
void getDefaulters(DefaulterList* out, const char* todayDate);

// Print formatted defaulter report.
void printDefaulterReport(const DefaulterList* list);

#endif // FEE_TRACKER_H
