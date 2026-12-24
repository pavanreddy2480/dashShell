#ifndef SYSCMD_HPP
#define SYSCMD_HPP

#include <string>
#include <vector>
#include <sys/types.h>

// Process launching and job control shared by single commands and pipelines.
class SYSCMD {
public:
    // Take control of the terminal and install the shell's signal handling.
    static void init();
    // Call in a freshly forked child: joins the job's process group
    // (pgid 0 = start a new one) and restores default signal handling.
    static void setupChild(pid_t pgid, bool background);
    // Replace the current (child) process with an external program.
    [[noreturn]] static void execProgram(const std::vector<std::string>& args);
    // Wait until every process of a foreground job has exited or stopped.
    static void waitForeground(pid_t pgid, const std::vector<pid_t>& pids);
    // Collect finished background processes so they don't stay zombies.
    static void reapBackground();
    // Put the terminal back in the mode the shell started with.
    static void restoreTerminal();
    static bool interactive;
};

#endif
