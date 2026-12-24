#include "pinfo.h"
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sys/types.h>
#include <unistd.h>
#ifdef __APPLE__
#include <libproc.h>
#include <sys/proc.h>
#else
#include <fstream>
#include <sstream>
#endif
using namespace std;

struct ProcessInfo {
    string status="Unknown";
    long long residentBytes=-1;
    string exePath;
};

#ifdef __APPLE__
static bool readProcess(pid_t pid,ProcessInfo& info){
    struct proc_bsdinfo bsd;
    errno=0;
    if(proc_pidinfo(pid,PROC_PIDTBSDINFO,0,&bsd,sizeof(bsd))<=0){
        if(errno==0)errno=ESRCH;
        return false;
    }
    switch(bsd.pbi_status){
        case SIDL: info.status="Starting"; break;
        case SRUN: info.status="Running"; break;
        case SSLEEP: info.status="Sleeping"; break;
        case SSTOP: info.status="Stopped"; break;
        case SZOMB: info.status="Zombie"; break;
    }
    // Unlike task_for_pid, this needs no special rights for your own processes.
    struct proc_taskinfo task;
    if(proc_pidinfo(pid,PROC_PIDTASKINFO,0,&task,sizeof(task))==(int)sizeof(task))
        info.residentBytes=task.pti_resident_size;
    char path[PROC_PIDPATHINFO_MAXSIZE];
    if(proc_pidpath(pid,path,sizeof(path))>0)info.exePath=path;
    return true;
}
#else
static bool readProcess(pid_t pid,ProcessInfo& info){
    string base="/proc/"+to_string(pid);
    ifstream statFile(base+"/stat");
    string stat;
    if(!getline(statFile,stat,'\0')){errno=ESRCH;return false;}
    // The name in parentheses may itself hold spaces and ')'.
    size_t end=stat.rfind(')');
    if(end!=string::npos&&end+2<stat.size()){
        switch(stat[end+2]){
            case 'R': info.status="Running"; break;
            case 'S': case 'D': case 'I': info.status="Sleeping"; break;
            case 'T': case 't': info.status="Stopped"; break;
            case 'Z': info.status="Zombie"; break;
        }
    }
    ifstream statm(base+"/statm");
    long long total,resident;
    if(statm>>total>>resident)info.residentBytes=resident*sysconf(_SC_PAGESIZE);
    char path[PATH_MAX];
    ssize_t len=readlink((base+"/exe").c_str(),path,sizeof(path));
    if(len>0)info.exePath.assign(path,len);
    return true;
}
#endif

void PINFO::handlePinfo(const vector<string>& args){
    if(args.size()>2){cerr<<"Usage: pinfo [pid]"<<endl;return;}
    pid_t pid=getpid();
    if(args.size()==2){
        char* end;
        errno=0;
        long value=strtol(args[1].c_str(),&end,10);
        if(args[1].empty()||*end||errno||value<=0||value>INT_MAX){
            cerr<<"pinfo: "<<args[1]<<": not a valid PID"<<endl;
            return;
        }
        pid=value;
    }

    ProcessInfo info;
    if(!readProcess(pid,info)){
        if(errno==ESRCH)cerr<<"pinfo: process with PID "<<pid<<" not found"<<endl;
        else cerr<<"pinfo: cannot read process "<<pid<<": "<<strerror(errno)<<endl;
        return;
    }

    // stderr is tried too, as stdin may be a pipe or a file.
    pid_t fgGroup=tcgetpgrp(STDIN_FILENO);
    if(fgGroup<0)fgGroup=tcgetpgrp(STDERR_FILENO);
    if(fgGroup>0&&getpgid(pid)==fgGroup)info.status+="+";

    cout<<"pid -- "<<pid<<"\n";
    cout<<"Process Status -- "<<info.status<<"\n";
    if(info.residentBytes>=0)cout<<"memory -- "<<info.residentBytes<<" bytes (Resident Memory)\n";
    else cout<<"memory -- [Unavailable]\n";

    if(info.exePath.empty())info.exePath="[Unavailable]";
    const char* home=getenv("HOME");
    if(home&&*home){
        string prefix=string(home)+"/";
        if(info.exePath.rfind(prefix,0)==0)info.exePath.replace(0,strlen(home),"~");
    }
    cout<<"Executable Path -- "<<info.exePath<<endl;
}
