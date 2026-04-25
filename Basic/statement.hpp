/*
 * File: statement.h
 * -----------------
 * This file defines the Statement abstract type and parsing entry point.
 */

#ifndef _statement_h
#define _statement_h

#include <string>
#include <sstream>
#include "evalstate.hpp"
#include "exp.hpp"
#include "Utils/tokenScanner.hpp"
#include "parser.hpp"
#include "Utils/error.hpp"
#include "Utils/strlib.hpp"

class Program; // forward declaration to avoid circular include

class Statement {

public:
    Statement();
    virtual ~Statement();

    // Execute this statement in the given environment and program
    virtual void execute(EvalState &state, Program &program) = 0;
};

// Factory: parse a BASIC statement from a line WITHOUT the leading line number
// The returned Statement* must be deleted by the caller (Program owns it)
Statement* parseStatement(const std::string& lineWithoutNumber);

#endif
