#ifndef IO_REDIRECTION_H
#define IO_REDIRECTION_H

#include "parser.h"

class IO {
public:
    // Point stdin/stdout of the current process at the command's files.
    static bool redirect(const Command& cmd);
    // Run a built-in inside the shell itself, undoing its redirections after.
    static void runBuiltin(const Command& cmd);
};

#endif
