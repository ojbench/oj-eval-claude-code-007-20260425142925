/*
 * File: program.cpp
 * -----------------
 * Implementation of the Program class that stores BASIC program lines
 * and their parsed statements, along with simple control-flow flags
 * used during RUN execution.
 */

#include "program.hpp"
#include "Utils/error.hpp"

Program::Program() = default;

Program::~Program() {
    clear();
}

void Program::clear() {
    // delete any parsed statements
    for (auto &p : parsedStmts) {
        delete p.second;
    }
    parsedStmts.clear();
    sourceLines.clear();
    clearControlFlags();
}

void Program::addSourceLine(int lineNumber, const std::string &line) {
    // replace or insert source line; clear any previous parsed stmt for this line
    auto it = parsedStmts.find(lineNumber);
    if (it != parsedStmts.end()) {
        delete it->second;
        parsedStmts.erase(it);
    }
    sourceLines[lineNumber] = line;
}

void Program::removeSourceLine(int lineNumber) {
    auto itp = parsedStmts.find(lineNumber);
    if (itp != parsedStmts.end()) {
        delete itp->second;
        parsedStmts.erase(itp);
    }
    sourceLines.erase(lineNumber);
}

std::string Program::getSourceLine(int lineNumber) {
    auto it = sourceLines.find(lineNumber);
    if (it == sourceLines.end()) return "";
    return it->second;
}

void Program::setParsedStatement(int lineNumber, Statement *stmt) {
    // must have a source line first
    if (sourceLines.find(lineNumber) == sourceLines.end()) {
        delete stmt; // avoid leak
        error("LINE NUMBER ERROR");
    }
    auto it = parsedStmts.find(lineNumber);
    if (it != parsedStmts.end()) {
        delete it->second;
        it->second = stmt;
    } else {
        parsedStmts[lineNumber] = stmt;
    }
}

Statement *Program::getParsedStatement(int lineNumber) {
    auto it = parsedStmts.find(lineNumber);
    if (it == parsedStmts.end()) return nullptr;
    return it->second;
}

int Program::getFirstLineNumber() {
    if (sourceLines.empty()) return -1;
    return sourceLines.begin()->first;
}

int Program::getNextLineNumber(int lineNumber) {
    auto it = sourceLines.upper_bound(lineNumber);
    if (it == sourceLines.end()) return -1;
    return it->first;
}

void Program::requestJump(int lineNumber) {
    pendingJump = lineNumber;
}

bool Program::hasPendingJump() const {
    return pendingJump != -1;
}

int Program::consumePendingJump() {
    int t = pendingJump;
    pendingJump = -1;
    return t;
}

void Program::requestStop() {
    stopFlag = true;
}

bool Program::shouldStop() const {
    return stopFlag;
}

void Program::clearControlFlags() {
    stopFlag = false;
    pendingJump = -1;
}
