// filehandler.cpp
// Campus Analytics Engine - M1: File Handler
// All txt read/write operations. No STL, no <algorithm>, no <ctime>.
// CSV parsing is done character-by-character (no getline split).
// IMPORTANT: Table structs are ~250 KB. Use pointer API; never stack-allocate
// a Table inside a function unless it is declared static.

#include "filehandler.h"
#include <fstream>
#include <iostream>

// =========================================================================
// Internal: write one Row to an open ofstream.
// Fields containing commas are wrapped in double-quotes.
// =========================================================================
static void writeRowToFile(std::ofstream& ofs, const Row& row) {
    for (int c = 0; c < row.count; c++) {
        if (c > 0) ofs << ',';
        bool needsQuote = false;
        for (int k = 0; row.fields[c][k] != '\0'; k++) {
            if (row.fields[c][k] == ',') { needsQuote = true; break; }
        }
        if (needsQuote) ofs << '"' << row.fields[c] << '"';
        else            ofs << row.fields[c];
    }
    ofs << '\n';
}

// =========================================================================
// Internal: parse one line (char buffer) into a Row.
// Handles quoted fields containing commas.  No getline split, no strtok.
// =========================================================================
static Row parseLine(const char* line, int lineLen) {
    Row row;
    row.count = 0;
    for (int c = 0; c < MAX_COLS; c++) row.fields[c][0] = '\0';

    int  fieldIdx = 0;
    int  charIdx  = 0;
    bool inQuote  = false;

    for (int i = 0; i < lineLen; i++) {
        char ch = line[i];
        if (ch == '\r' || ch == '\n') break;

        if (inQuote) {
            if (ch == '"') { inQuote = false; }
            else {
                if (charIdx < MAX_FIELD_LEN - 1)
                    row.fields[fieldIdx][charIdx++] = ch;
            }
        } else {
            if (ch == '"') {
                inQuote = true;
            } else if (ch == ',') {
                row.fields[fieldIdx][charIdx] = '\0';
                fieldIdx++;
                charIdx = 0;
                if (fieldIdx >= MAX_COLS) break;
            } else {
                if (charIdx < MAX_FIELD_LEN - 1)
                    row.fields[fieldIdx][charIdx++] = ch;
            }
        }
    }
    // Null-terminate last field
    if (fieldIdx < MAX_COLS) {
        row.fields[fieldIdx][charIdx] = '\0';
        if (fieldIdx > 0 || charIdx > 0)
            row.count = fieldIdx + 1;
    }
    return row;
}

// =========================================================================
// readTXT
// Reads the file character-by-character, builds lines, parses each line.
// First non-empty line → header; subsequent lines → data rows.
// =========================================================================
void readTXT(const char* filename, Table* out) {
    out->rowCount = 0;
    out->header.count = 0;
    for (int c = 0; c < MAX_COLS; c++) out->header.fields[c][0] = '\0';

    std::ifstream ifs(filename);
    if (!ifs.is_open()) return;   // file doesn't exist yet — empty table

    // Line buffer: MAX_COLS fields * MAX_FIELD_LEN chars + commas + quotes
    const int LINE_BUF = MAX_COLS * MAX_FIELD_LEN + 64;
    char line[LINE_BUF];
    int  lineLen    = 0;
    bool headerDone = false;

    char ch;
    while (ifs.get(ch)) {
        if (ch == '\n' || ch == '\r') {
            if (lineLen == 0) continue;    // skip blank lines
            line[lineLen] = '\0';
            Row row = parseLine(line, lineLen);
            lineLen = 0;

            if (!headerDone) {
                if (row.count > 0) { out->header = row; headerDone = true; }
            } else {
                if (row.count > 0 && out->rowCount < MAX_ROWS)
                    out->rows[out->rowCount++] = row;
            }
        } else {
            if (lineLen < LINE_BUF - 1) line[lineLen++] = ch;
        }
    }
    // Handle file not ending with newline
    if (lineLen > 0) {
        line[lineLen] = '\0';
        Row row = parseLine(line, lineLen);
        if (!headerDone) {
            if (row.count > 0) out->header = row;
        } else {
            if (row.count > 0 && out->rowCount < MAX_ROWS)
                out->rows[out->rowCount++] = row;
        }
    }
    ifs.close();
}

// =========================================================================
// writeTXT — overwrite file: header row, then all data rows.
// =========================================================================
void writeTXT(const char* filename, const Table* table) {
    std::ofstream ofs(filename);
    if (!ofs.is_open()) {
        std::cerr << "[ERROR] Cannot open for writing: " << filename << "\n";
        return;
    }
    writeRowToFile(ofs, table->header);
    for (int r = 0; r < table->rowCount; r++)
        writeRowToFile(ofs, table->rows[r]);
    ofs.close();
}

// =========================================================================
// appendTXT — append one row without loading the full file.
// =========================================================================
void appendTXT(const char* filename, const Row& row) {
    std::ofstream ofs(filename, std::ios::app);
    if (!ofs.is_open()) {
        std::cerr << "[ERROR] Cannot open for appending: " << filename << "\n";
        return;
    }
    writeRowToFile(ofs, row);
    ofs.close();
}

// =========================================================================
// findRow — linear search; returns index or -1.
// =========================================================================
int findRow(const Table* table, int colIndex, const char* value) {
    for (int r = 0; r < table->rowCount; r++) {
        if (colIndex < table->rows[r].count)
            if (strEqual(table->rows[r].fields[colIndex], value))
                return r;
    }
    return -1;
}

// =========================================================================
// rowExists
// =========================================================================
bool rowExists(const Table* table, int colIndex, const char* value) {
    return findRow(table, colIndex, value) != -1;
}

// =========================================================================
// String helpers — no <cstring>, no <string>
// =========================================================================

void strCopy(char* dst, const char* src) {
    int i = 0;
    while (src[i] != '\0') { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

int strLen(const char* s) {
    int i = 0;
    while (s[i] != '\0') i++;
    return i;
}

int strEqual(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return 0;
        i++;
    }
    return (a[i] == '\0' && b[i] == '\0') ? 1 : 0;
}

int strContains(const char* haystack, const char* needle) {
    int hLen = strLen(haystack);
    int nLen = strLen(needle);
    if (nLen == 0) return 1;
    if (nLen > hLen) return 0;
    for (int i = 0; i <= hLen - nLen; i++) {
        int match = 1;
        for (int j = 0; j < nLen; j++) {
            if (haystack[i+j] != needle[j]) { match = 0; break; }
        }
        if (match) return 1;
    }
    return 0;
}

int strToInt(const char* s) {
    int result = 0;
    int sign   = 1;
    int i      = 0;
    if (s[0] == '-') { sign = -1; i = 1; }
    for (; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') break;
        result = result * 10 + (s[i] - '0');
    }
    return result * sign;
}

double strToDouble(const char* s) {
    double result  = 0.0;
    double decimal = 0.0;
    int    sign    = 1;
    int    i       = 0;
    bool   inFrac  = false;
    double divisor = 10.0;

    if (s[0] == '-') { sign = -1; i = 1; }
    for (; s[i] != '\0'; i++) {
        if (s[i] == '.') { inFrac = true; continue; }
        if (s[i] < '0' || s[i] > '9') break;
        if (!inFrac) {
            result = result * 10.0 + (s[i] - '0');
        } else {
            decimal += (s[i] - '0') / divisor;
            divisor *= 10.0;
        }
    }
    return sign * (result + decimal);
}

char* intToStr(int n, char* buf) {
    if (n == 0) { buf[0] = '0'; buf[1] = '\0'; return buf; }
    char tmp[24];
    int  i   = 0;
    int  neg = (n < 0);
    if (neg) n = -n;
    while (n > 0) { tmp[i++] = '0' + (n % 10); n /= 10; }
    int start = 0;
    if (neg) buf[start++] = '-';
    for (int j = i - 1; j >= 0; j--) buf[start++] = tmp[j];
    buf[start] = '\0';
    return buf;
}

// =========================================================================
// makeRow
// =========================================================================
Row makeRow(const char* f0, const char* f1, const char* f2,
            const char* f3, const char* f4, const char* f5,
            const char* f6, const char* f7) {
    Row row;
    row.count = 0;
    for (int c = 0; c < MAX_COLS; c++) row.fields[c][0] = '\0';

    const char* args[8] = { f0, f1, f2, f3, f4, f5, f6, f7 };
    for (int i = 0; i < 8; i++) {
        if (args[i] == 0) break;
        strCopy(row.fields[i], args[i]);
        row.count++;
    }
    return row;
}

// =========================================================================
// printRow (debug)
// =========================================================================
void printRow(const Row& row) {
    for (int c = 0; c < row.count; c++) {
        if (c > 0) std::cout << ", ";
        std::cout << row.fields[c];
    }
    std::cout << "\n";
}
