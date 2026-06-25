#ifndef FILEHANDLER_H
#define FILEHANDLER_H

// -------------------------------------------------------------------------
// Size limits — kept modest to avoid stack overflow.
// Table objects MUST be declared at file/global scope or as static locals,
// never as local variables inside functions (they are ~250 KB each).
// -------------------------------------------------------------------------
const int MAX_ROWS      = 500;
const int MAX_COLS      = 10;
const int MAX_FIELD_LEN = 128;

// -------------------------------------------------------------------------
// Row: one parsed line from a CSV txt file.
// -------------------------------------------------------------------------
struct Row {
    char fields[MAX_COLS][MAX_FIELD_LEN];
    int  count;
};

// -------------------------------------------------------------------------
// Table: full contents of one txt file.
// ~250 KB — declare at global/static scope, NOT as a local variable.
// -------------------------------------------------------------------------
struct Table {
    Row header;
    Row rows[MAX_ROWS];
    int rowCount;
};

// =========================================================================
// Public API
// =========================================================================

// Read entire file into *out.  Skips header line (stores it separately).
// Parses each line character-by-character — NO getline split used.
void readTXT(const char* filename, Table* out);

// Overwrite file: header first, then all data rows.
// Fields containing commas are automatically wrapped in double-quotes.
void writeTXT(const char* filename, const Table* table);

// Append a single Row to the file without loading it fully.
void appendTXT(const char* filename, const Row& row);

// Linear search: returns index of first row where fields[colIndex] == value,
// or -1 if not found.
int findRow(const Table* table, int colIndex, const char* value);

// Returns true if any row has value at colIndex.
bool rowExists(const Table* table, int colIndex, const char* value);

// =========================================================================
// String helpers (used by all modules — no <string> or <cstring>)
// =========================================================================
void strCopy(char* dst, const char* src);
int  strLen(const char* s);
int  strEqual(const char* a, const char* b);      // 1 = equal
int  strContains(const char* haystack, const char* needle); // 1 = found

// Convert a string to integer (no atoi/strtol)
int  strToInt(const char* s);

// Convert a string to double (no atof/strtod)
double strToDouble(const char* s);

// Convert integer to string into buf; returns buf.
char* intToStr(int n, char* buf);

// =========================================================================
// Row builders
// =========================================================================

// Build a Row from up to 8 field strings (pass 0/NULL to stop early).
Row makeRow(const char* f0,
            const char* f1 = 0, const char* f2 = 0,
            const char* f3 = 0, const char* f4 = 0,
            const char* f5 = 0, const char* f6 = 0,
            const char* f7 = 0);

// Print a Row to stdout (comma-separated) — debug helper.
void printRow(const Row& row);

#endif // FILEHANDLER_H
