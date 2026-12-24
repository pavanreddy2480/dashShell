#include "pipes.h"
#include "commands.h"
#include "fg.h"
#include "io.h"
#include <cstdio>
#include <iostream>
#include <unistd.h>
using namespace std;

[[noreturn]] static void runChild(const Command& cmd){
    if(!IO::redirect(cmd))_exit(1);
    if(cmd.argv.empty())_exit(0); // only a redirection, e.g. "> file"
    if(customCommands::isBuiltin(cmd.argv[0])){
        customCommands::cmd(cmd.argv);
        cout.flush();
        _exit(0);
    }
    SYSCMD::execProgram(cmd.argv);
}

void Pipes::run(const Pipeline& job){
    const auto& cmds=job.commands;
    if(cmds.empty())return;

    // Anything still buffered would be printed again by every child.
    cout.flush();

    vector<pid_t> pids;
    pid_t pgid=0;
    int prevRead=-1; // read end of the pipe from the previous command
    for(size_t i=0;i<cmds.size();i++){
        int fd[2]={-1,-1};
        if(i+1<cmds.size()&&pipe(fd)<0){perror("pipe");break;}

        pid_t pid=fork();
        if(pid<0){
            perror("fork");
            if(fd[0]>=0){close(fd[0]);close(fd[1]);}
            break;
        }
        if(pid==0){
            SYSCMD::setupChild(pgid,job.background);
            if(prevRead>=0){dup2(prevRead,STDIN_FILENO);close(prevRead);}
            if(fd[1]>=0){dup2(fd[1],STDOUT_FILENO);close(fd[0]);close(fd[1]);}
            runChild(cmds[i]);
        }

        if(pgid==0)pgid=pid;
        if(SYSCMD::interactive)setpgid(pid,pgid);
        pids.push_back(pid);
        if(prevRead>=0)close(prevRead);
        if(fd[1]>=0)close(fd[1]);
        prevRead=fd[0];
    }
    if(prevRead>=0)close(prevRead);
    if(pids.empty())return;

    if(job.background)cout<<"Background process with PID: "<<pids.back()<<endl;
    else SYSCMD::waitForeground(pgid,pids);
}
