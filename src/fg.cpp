#include "fg.h"
#include "signals.h"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
using namespace std;

bool SYSCMD::interactive=false;
static struct termios shellModes;

void SYSCMD::init(){
    interactive=isatty(STDIN_FILENO);
    if(!interactive)return;

    // If we were started in the background, wait until we're in the foreground.
    while(tcgetpgrp(STDIN_FILENO)!=getpgrp())kill(-getpgrp(),SIGTTIN);

    struct sigaction sa;
    memset(&sa,0,sizeof(sa));
    sa.sa_handler=signalHandler;
    sa.sa_flags=SA_RESTART;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT,&sa,nullptr);
    signal(SIGQUIT,SIG_IGN);
    signal(SIGTSTP,SIG_IGN);
    signal(SIGTTIN,SIG_IGN);
    signal(SIGTTOU,SIG_IGN); // otherwise taking the terminal back would stop us

    setpgid(0,0); // fails harmlessly when we are already a session leader
    tcsetpgrp(STDIN_FILENO,getpgrp());
    tcgetattr(STDIN_FILENO,&shellModes);
}

void SYSCMD::setupChild(pid_t pgid,bool background){
    if(!interactive)return;
    if(pgid==0)pgid=getpid();
    setpgid(0,pgid);
    // Done here and in the parent, so it holds whichever runs first.
    if(!background)tcsetpgrp(STDIN_FILENO,pgid);
    for(int sig:{SIGINT,SIGQUIT,SIGTSTP,SIGTTIN,SIGTTOU})signal(sig,SIG_DFL);
}

void SYSCMD::execProgram(const vector<string>& args){
    vector<char*> argv;
    for(const auto& arg:args)argv.push_back(const_cast<char*>(arg.c_str()));
    argv.push_back(nullptr);
    execvp(argv[0],argv.data());
    int err=errno;
    if(err==ENOENT&&args[0].find('/')==string::npos)cerr<<args[0]<<": command not found"<<endl;
    else cerr<<args[0]<<": "<<strerror(err)<<endl;
    _exit(err==ENOENT?127:126);
}

void SYSCMD::waitForeground(pid_t pgid,const vector<pid_t>& pids){
    if(interactive)tcsetpgrp(STDIN_FILENO,pgid);

    bool stopped=false,interruptedJob=false,killed=false;
    for(pid_t pid:pids){
        int status;
        pid_t r;
        while((r=waitpid(pid,&status,WUNTRACED))<0&&errno==EINTR){}
        if(r<0)continue;
        if(WIFSTOPPED(status))stopped=true;
        if(WIFSIGNALED(status)){
            killed=true;
            if(WTERMSIG(status)==SIGINT)interruptedJob=true;
        }
    }

    if(!interactive)return;
    tcsetpgrp(STDIN_FILENO,getpgrp());
    // A killed or stopped program may have left the terminal in an odd mode.
    if(stopped||killed)restoreTerminal();
    if(stopped)cout<<"\n[Shell] Foreground process "<<pgid<<" stopped"<<endl;
    else if(interruptedJob)cout<<"\n[Shell] Foreground process "<<pgid<<" interrupted"<<endl;
}

void SYSCMD::restoreTerminal(){
    if(interactive)tcsetattr(STDIN_FILENO,TCSANOW,&shellModes);
}

void SYSCMD::reapBackground(){
    while(waitpid(-1,nullptr,WNOHANG)>0){}
}
