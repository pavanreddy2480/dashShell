#include "ls.h"
#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <dirent.h>
#include <grp.h>
#include <pwd.h>
#include <sys/stat.h>
#include <unistd.h>
using namespace std;

static void printError(const string& path){
    int err=errno;
    cerr<<"ls: cannot access "<<path<<": "<<strerror(err)<<endl;
}

void LS::run(const vector<string>& args){LS ls;ls.ls(args);}

string LS::getPermissions(mode_t mode){
    string perms;
    if(S_ISREG(mode))perms+="-";
    else if(S_ISDIR(mode))perms+="d";
    else if(S_ISLNK(mode))perms+="l";
    else if(S_ISCHR(mode))perms+="c";
    else if(S_ISBLK(mode))perms+="b";
    else if(S_ISFIFO(mode))perms+="p";
    else if(S_ISSOCK(mode))perms+="s";
    else perms+="?";
    perms+=(mode&S_IRUSR)?"r":"-";
    perms+=(mode&S_IWUSR)?"w":"-";
    perms+=(mode&S_IXUSR)?"x":"-";
    perms+=(mode&S_IRGRP)?"r":"-";
    perms+=(mode&S_IWGRP)?"w":"-";
    perms+=(mode&S_IXGRP)?"x":"-";
    perms+=(mode&S_IROTH)?"r":"-";
    perms+=(mode&S_IWOTH)?"w":"-";
    perms+=(mode&S_IXOTH)?"x":"-";
    return perms;
}

void LS::listFile(const string& path,const string& name,bool longFmt){
    if(!longFmt){cout<<name<<endl;return;}

    struct stat st;
    // lstat, so that symbolic links (broken ones too) are shown as links.
    if(lstat(path.c_str(),&st)==-1){printError(path);return;}
    cout<<getPermissions(st.st_mode)<<" "<<setw(2)<<st.st_nlink<<" ";
    struct passwd* pw=getpwuid(st.st_uid);
    struct group* gr=getgrgid(st.st_gid);
    cout<<(pw?pw->pw_name:to_string(st.st_uid))<<" ";
    cout<<(gr?gr->gr_name:to_string(st.st_gid))<<" ";
    cout<<setw(6)<<st.st_size<<" ";
    char timebuf[80];strftime(timebuf,sizeof(timebuf),"%b %d %H:%M",localtime(&st.st_mtime));
    cout<<timebuf<<" "<<name;
    if(S_ISLNK(st.st_mode)){
        char target[PATH_MAX];
        ssize_t len=readlink(path.c_str(),target,sizeof(target));
        if(len>=0)cout<<" -> "<<string(target,len);
    }
    cout<<endl;
}

void LS::listDir(const string& dir,bool showAll,bool longFmt){
    DIR* dp=opendir(dir.c_str());
    if(!dp){printError(dir);return;}
    vector<string> names;
    struct dirent* entry;
    while((entry=readdir(dp))!=NULL){
        if(showAll||entry->d_name[0]!='.')names.push_back(entry->d_name);
    }
    closedir(dp);
    sort(names.begin(),names.end());
    for(const auto& name:names)listFile(dir+"/"+name,name,longFmt);
}

void LS::ls(const vector<string>& args){
    bool showAll=false,longFmt=false;vector<string>paths;
    for(size_t j=1;j<args.size();j++){
        const auto& arg=args[j];
        if(arg.size()>1&&arg[0]=='-'){
            for(size_t i=1;i<arg.size();i++){
                if(arg[i]=='a')showAll=true;
                else if(arg[i]=='l')longFmt=true;
                else{cerr<<"ls: unknown option "<<arg<<" (supported: -a, -l)"<<endl;return;}
            }
        }else{
            paths.push_back(arg);
        }
    }
    if(paths.empty())paths.push_back(".");
    for(size_t i=0;i<paths.size();i++){
        struct stat st;
        // Follow links to directories, but still list a broken link itself.
        if(stat(paths[i].c_str(),&st)==-1&&lstat(paths[i].c_str(),&st)==-1){printError(paths[i]);continue;}
        if(S_ISDIR(st.st_mode)){
            if(paths.size()>1)cout<<paths[i]<<":"<<endl;
            listDir(paths[i],showAll,longFmt);
            if(i!=paths.size()-1)cout<<endl;
        }else{
            // Named explicitly, so shown even if hidden.
            listFile(paths[i],paths[i],longFmt);
        }
    }
}
