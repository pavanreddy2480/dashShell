// Not named signal.h: with -Ilib that would shadow the system <signal.h>.
#ifndef SIGNALS_H
#define SIGNALS_H

#include <csignal>

extern volatile std::sig_atomic_t atPrompt;     // set while readline() is running
extern volatile std::sig_atomic_t interrupted;  // set by a Ctrl-C the prompt did not handle

void signalHandler(int signum);

#endif
