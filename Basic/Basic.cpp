/*
 * File: Basic.cpp
 * ---------------
 * BASIC interpreter main loop and command processing.
 */

#include <cctype>
#include <iostream>
#include <string>
#include "exp.hpp"
#include "parser.hpp"
#include "program.hpp"
#include "statement.hpp"
#include "Utils/error.hpp"
#include "Utils/tokenScanner.hpp"
#include "Utils/strlib.hpp"

static std::string toUpper(const std::string &s) {
    std::string t = s;
    for (char &c : t) c = toupper(static_cast<unsigned char>(c));
    return t;
}

static void runFrom(Program &program, EvalState &state, int startLine) {
    // Execute program starting from startLine (or first line if startLine == -1)
    program.clearControlFlags();
    int current = (startLine == -1) ? program.getFirstLineNumber() : startLine;
    while (current != -1) {
        if (program.shouldStop()) break;
        std::string src = program.getSourceLine(current);
        if (src.empty()) {
            error("LINE NUMBER ERROR");
        }
        // Extract the statement text after the first space
        std::string stmtText;
        size_t pos = src.find(' ');
        if (pos == std::string::npos || pos + 1 >= src.size()) {
            // Empty body -> just advance
            stmtText = "";
        } else {
            stmtText = src.substr(pos + 1);
        }
        Statement *stmt = program.getParsedStatement(current);
        if (!stmt) {
            if (stmtText.empty()) {
                // no-op line
            } else {
                stmt = parseStatement(stmtText);
                program.setParsedStatement(current, stmt);
            }
        }
        if (stmt) stmt->execute(state, program);
        if (program.hasPendingJump()) {
            int target = program.consumePendingJump();
            std::string exists = program.getSourceLine(target);
            if (exists.empty()) error("LINE NUMBER ERROR");
            current = target;
            continue;
        }
        current = program.getNextLineNumber(current);
    }
}

void processLine(std::string line, Program &program, EvalState &state);

int main() {
    EvalState state;
    Program program;
    while (true) {
        try {
            std::string input;
            if (!std::getline(std::cin, input)) break;
            if (input.empty()) continue;
            processLine(input, program, state);
        } catch (ErrorException &ex) {
            std::cout << ex.getMessage() << std::endl;
        }
    }
    return 0;
}

void processLine(std::string line, Program &program, EvalState &state) {
    TokenScanner scanner;
    scanner.ignoreWhitespace();
    scanner.scanNumbers();
    scanner.setInput(line);

    if (!scanner.hasMoreTokens()) return;
    std::string first = scanner.nextToken();
    TokenType ttype = scanner.getTokenType(first);

    if (ttype == NUMBER) {
        // program line
        int lineNumber = stringToInteger(first);
        // Remaining part of the line, preserving exact original spacing in source storage
        if (!scanner.hasMoreTokens()) {
            // empty body -> delete line
            program.removeSourceLine(lineNumber);
            return;
        }
        // Store full original line to preserve formatting for LIST
        program.addSourceLine(lineNumber, line);
        // Parse and attach statement now for faster RUN
        std::string rest;
        // Extract rest of tokens with single spaces in between to form parsable text
        // But for parsed stmt we can just take substring after first space in original line
        size_t pos = line.find(' ');
        if (pos != std::string::npos && pos + 1 < line.size()) rest = line.substr(pos + 1);
        if (!rest.empty()) {
            Statement *stmt = parseStatement(rest);
            program.setParsedStatement(lineNumber, stmt);
        }
        return;
    }

    std::string cmd = toUpper(first);

    if (cmd == "RUN") {
        runFrom(program, state, -1);
        return;
    }
    if (cmd == "LIST") {
        for (int ln = program.getFirstLineNumber(); ln != -1; ln = program.getNextLineNumber(ln)) {
            std::cout << program.getSourceLine(ln) << std::endl;
        }
        return;
    }
    if (cmd == "CLEAR") {
        program.clear();
        state.Clear();
        return;
    }
    if (cmd == "QUIT") {
        // Exit interpreter
        std::exit(0);
    }
    if (cmd == "HELP") {
        std::cout << "Minimal BASIC. Commands: RUN, LIST, CLEAR, QUIT. Statements: REM, LET, PRINT, INPUT, END, GOTO, IF ... THEN ..." << std::endl;
        return;
    }

    // Immediate-mode statement: parse and execute
    scanner.saveToken(first); // re-feed for parseStatement to see the keyword
    // Reconstruct remaining line text starting from the saved token
    // Simple approach: use original input line
    Statement *stmt = parseStatement(line);
    stmt->execute(state, program);

    // If statement requested a jump, continue running from that line
    if (program.hasPendingJump()) {
        int target = program.consumePendingJump();
        std::string exists = program.getSourceLine(target);
        if (exists.empty()) error("LINE NUMBER ERROR");
        runFrom(program, state, target);
    }
}
