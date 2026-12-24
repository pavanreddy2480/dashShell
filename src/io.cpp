#include "io.h"
#include "commands.h"
#include <cerrno>
#include <cstring>
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
using namespace std;

static bool openOnto(const string& file,int flags,int target){
    int fd=open(file.c_str(),flags,0644);
    if(fd<0){
        cerr<<file<<": "<<strerror(errno)<<endl;
        return false;
    }
    if(fd!=target){dup2(fd,target);close(fd);}
    return true;
}

bool IO::redirect(const Command& cmd){
    if(!cmd.inputFile.empty()&&!openOnto(cmd.inputFile,O_RDONLY,STDIN_FILENO))return false;
    if(!cmd.outputFile.empty()){
        int flags=O_WRONLY|O_CREAT|(cmd.append?O_APPEND:O_TRUNC);
        if(!openOnto(cmd.outputFile,flags,STDOUT_FILENO))return false;
    }
    return true;
}

void IO::runBuiltin(const Command& cmd){
    cout.flush();
    int savedIn=fcntl(STDIN_FILENO,F_DUPFD_CLOEXEC,10);
    int savedOut=fcntl(STDOUT_FILENO,F_DUPFD_CLOEXEC,10);
    if(redirect(cmd))customCommands::cmd(cmd.argv);
    cout.flush();
    cout.clear(); // a failed write (e.g. disk full) must not silence the shell
    if(savedIn>=0){dup2(savedIn,STDIN_FILENO);close(savedIn);}
    if(savedOut>=0){dup2(savedOut,STDOUT_FILENO);close(savedOut);}
}
