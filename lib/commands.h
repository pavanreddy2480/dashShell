#ifndef CUSTOMCOMMANDS_H
#define CUSTOMCOMMANDS_H

#include <string>
#include <vector>

class customCommands {
public:
    static std::string prevDir;
    static void cmd(const std::vector<std::string>& s);
    static bool isBuiltin(const std::string& cmd);
    static const std::vector<std::string>& builtins();
};

#endif
