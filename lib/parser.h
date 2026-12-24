#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>

struct Command {
    std::vector<std::string> argv;
    std::string inputFile;
    std::string outputFile;
    bool append = false;
};

// One or more commands joined by '|', optionally ended by '&'.
struct Pipeline {
    std::vector<Command> commands;
    bool background = false;
};

class Parser {
public:
    // Splits a whole input line. Returns false and sets `error` when the line
    // is malformed, in which case nothing should be run.
    static bool parse(const std::string& line, std::vector<Pipeline>& result, std::string& error);

private:
    struct Token {
        std::string text;
        bool isOperator;
    };
    static bool tokenize(const std::string& line, std::vector<Token>& tokens, std::string& error);
};

#endif
