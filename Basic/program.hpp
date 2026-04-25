/*
 * File: program.h
 * ---------------
 * This interface exports a Program class for storing a BASIC
 * program.
 */

#ifndef _program_h
#define _program_h

#include <string>
#include <map>
#include "statement.hpp"

class Statement;

/*
 * This class stores the lines in a BASIC program.  Each line
 * in the program is stored in order according to its line number.
 * Moreover, each line in the program is associated with two
 * components:
 *
 * 1. The source line, which is the complete line (including the
 *    line number) that was entered by the user.
 *
 * 2. The parsed representation of that statement, which is a
 *    pointer to a Statement.
 */

class Program {

public:

    Program();
    ~Program();

    // Remove all lines and parsed statements
    void clear();

    // Add/replace a source line (full original text including line number)
    void addSourceLine(int lineNumber, const std::string& line);

    // Remove a source line (and its parsed statement if present)
    void removeSourceLine(int lineNumber);

    // Get stored source line (empty string if missing)
    std::string getSourceLine(int lineNumber);

    // Attach parsed statement to an existing line (replacing previous)
    void setParsedStatement(int lineNumber, Statement *stmt);

    // Retrieve parsed statement pointer (nullptr if none)
    Statement *getParsedStatement(int lineNumber);

    // Return first/next line numbers in ascending order
    int getFirstLineNumber();
    int getNextLineNumber(int lineNumber);

    // Control flow helpers used during RUN
    void requestJump(int lineNumber);      // set next line to jump to
    bool hasPendingJump() const;           // whether a jump is pending
    int consumePendingJump();              // consume and return pending jump

    void requestStop();                    // signal END encountered
    bool shouldStop() const;               // check END flag
    void clearControlFlags();              // clear jump and stop flags

private:
    std::map<int, std::string> sourceLines;      // lineNumber -> full original line
    std::map<int, Statement*> parsedStmts;       // lineNumber -> parsed statement

    // Control flow state for RUN
    bool stopFlag = false;
    int pendingJump = -1;
};

#endif
