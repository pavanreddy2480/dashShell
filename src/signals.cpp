#include "signals.h"
#include <cstdio>
#include <unistd.h>
#include <readline/readline.h>

volatile std::sig_atomic_t atPrompt=0;
volatile std::sig_atomic_t interrupted=0;

// Foreground jobs run in their own process group, so the terminal delivers
// Ctrl-C and Ctrl-Z to them directly. This only sees Ctrl-C meant for the shell.
void signalHandler(int signum){
    if(signum!=SIGINT)return;
    interrupted=1;
    // rl_done: Enter was already pressed and readline() is about to return, so
    // there is no line left to clear. operate() drops the command instead.
    if(!atPrompt||rl_done)return;
    interrupted=0;
    // Readline catches the signal first and re-raises it from normal context,
    // so calling its functions here is safe.
    ssize_t n=write(STDOUT_FILENO,"\n",1);
    (void)n;
    rl_on_new_line();
    rl_replace_line("",0);
    rl_redisplay();
}
