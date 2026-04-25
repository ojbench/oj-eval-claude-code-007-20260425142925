/*
 * File: statement.cpp
 * -------------------
 * Implements BASIC statements and the parseStatement factory.
 */

#include "statement.hpp"
#include "program.hpp"
#include "parser.hpp"
#include "Utils/strlib.hpp"
#include <iostream>

// Base class trivial ctors
Statement::Statement() = default;
Statement::~Statement() = default;

// ---------------- Concrete statements ----------------

class RemStatement : public Statement {
public:
    explicit RemStatement(const std::string &/*comment*/) {}
    void execute(EvalState &/*state*/, Program &/*program*/) override {}
};

class LetStatement : public Statement {
public:
    explicit LetStatement(Expression *exp) : exp(exp) {}
    ~LetStatement() override { delete exp; }
    void execute(EvalState &state, Program &/*program*/) override {
        // LET expects an assignment expression like x = <expr>
        (void) exp->eval(state);
    }
private:
    Expression *exp;
};

class PrintStatement : public Statement {
public:
    explicit PrintStatement(Expression *exp) : exp(exp) {}
    ~PrintStatement() override { delete exp; }
    void execute(EvalState &state, Program &/*program*/) override {
        int val = exp->eval(state);
        std::cout << val << std::endl;
    }
private:
    Expression *exp;
};

class InputStatement : public Statement {
public:
    explicit InputStatement(const std::string &var) : var(var) {}
    void execute(EvalState &state, Program &/*program*/) override {
        while (true) {
            std::cout << " ? " << std::flush;
            std::string line;
            if (!std::getline(std::cin, line)) {
                // EOF: treat as zero
                state.setValue(var, 0);
                std::cout << std::endl;
                return;
            }
            line = trim(line);
            bool neg = false;
            if (!line.empty() && (line[0] == '+' || line[0] == '-')) {
                neg = (line[0] == '-');
                line = trim(line.substr(1));
            }
            bool ok = !line.empty();
            for (char c : line) if (!isdigit(static_cast<unsigned char>(c))) { ok = false; break; }
            if (ok) {
                long long val = 0;
                try {
                    val = std::stoll(line);
                } catch (...) { ok = false; }
                if (ok) {
                    if (neg) val = -val;
                    state.setValue(var, static_cast<int>(val));
                    return;
                }
            }
            std::cout << "INVALID NUMBER" << std::endl;
        }
    }
private:
    std::string var;
};

class EndStatement : public Statement {
public:
    void execute(EvalState &/*state*/, Program &program) override {
        program.requestStop();
    }
};

class GotoStatement : public Statement {
public:
    explicit GotoStatement(int target) : target(target) {}
    void execute(EvalState &/*state*/, Program &program) override {
        program.requestJump(target);
    }
private:
    int target;
};

class IfStatement : public Statement {
public:
    IfStatement(Expression *lhs, const std::string &op, Expression *rhs, int target)
        : lhs(lhs), rhs(rhs), op(op), target(target) {}
    ~IfStatement() override { delete lhs; delete rhs; }
    void execute(EvalState &state, Program &program) override {
        int a = lhs->eval(state);
        int b = rhs->eval(state);
        bool cond = false;
        if (op == "=") cond = (a == b);
        else if (op == "<") cond = (a < b);
        else if (op == ">") cond = (a > b);
        else error("SYNTAX ERROR");
        if (cond) program.requestJump(target);
    }
private:
    Expression *lhs;
    Expression *rhs;
    std::string op;
    int target;
};

// ---------------- Parsing helpers ----------------

static std::string toUpper(const std::string &s) {
    std::string t = s;
    for (char &c : t) c = toupper(static_cast<unsigned char>(c));
    return t;
}

Statement* parseStatement(const std::string& lineWithoutNumber) {
    TokenScanner scanner;
    scanner.ignoreWhitespace();
    scanner.scanNumbers();
    scanner.setInput(lineWithoutNumber);

    if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
    std::string kw = scanner.nextToken();
    std::string KW = toUpper(kw);

    if (KW == "REM") {
        // rest of line ignored
        return new RemStatement("");
    }
    if (KW == "LET") {
        // Parse assignment expression (e.g., x = expr)
        // Build a small input consisting of tokens after LET and parse as expression
        std::string rest;
        while (scanner.hasMoreTokens()) {
            std::string t = scanner.nextToken();
            rest += (rest.empty() ? "" : " ") + t;
        }
        if (rest.empty()) error("SYNTAX ERROR");
        TokenScanner s2;
        s2.ignoreWhitespace();
        s2.scanNumbers();
        s2.setInput(rest);
        Expression *exp = parseExp(s2);
        return new LetStatement(exp);
    }
    if (KW == "PRINT") {
        // Parse expression to print
        Expression *exp = nullptr;
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        exp = parseExp(scanner);
        return new PrintStatement(exp);
    }
    if (KW == "INPUT") {
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::string varTok = scanner.nextToken();
        // Accept WORD or NUMBER token as variable name
        return new InputStatement(varTok);
    }
    if (KW == "END") {
        // Must be the only token
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
        return new EndStatement();
    }
    if (KW == "GOTO") {
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::string numTok = scanner.nextToken();
        TokenScanner tmp;
        tmp.ignoreWhitespace(); tmp.scanNumbers(); tmp.setInput(numTok);
        if (tmp.getTokenType(numTok) != NUMBER && tmp.getTokenType(numTok) != WORD) error("SYNTAX ERROR");
        int target = stringToInteger(numTok);
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
        return new GotoStatement(target);
    }
    if (KW == "IF") {
        // Collect tokens up to THEN
        std::string beforeThen;
        while (scanner.hasMoreTokens()) {
            std::string t = scanner.nextToken();
            if (toUpper(t) == "THEN") break;
            beforeThen += (beforeThen.empty() ? "" : " ") + t;
        }
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::string lineTok = scanner.nextToken();
        int target = stringToInteger(lineTok);
        // Split beforeThen into lhs op rhs
        TokenScanner s3; s3.ignoreWhitespace(); s3.scanNumbers(); s3.setInput(beforeThen);
        // Read tokens until op
        std::string lhsStr, op;
        std::string token;
        while (s3.hasMoreTokens()) {
            token = s3.nextToken();
            if (token == "<" || token == ">" || token == "=") { op = token; break; }
            lhsStr += (lhsStr.empty() ? "" : " ") + token;
        }
        if (op.empty()) error("SYNTAX ERROR");
        std::string rhsStr;
        while (s3.hasMoreTokens()) {
            rhsStr += (rhsStr.empty() ? "" : " ") + s3.nextToken();
        }
        if (lhsStr.empty() || rhsStr.empty()) error("SYNTAX ERROR");
        TokenScanner sl; sl.ignoreWhitespace(); sl.scanNumbers(); sl.setInput(lhsStr);
        TokenScanner sr; sr.ignoreWhitespace(); sr.scanNumbers(); sr.setInput(rhsStr);
        Expression *lhs = parseExp(sl);
        Expression *rhs = parseExp(sr);
        return new IfStatement(lhs, op, rhs, target);
    }

    error("SYNTAX ERROR");
    return nullptr;
}
