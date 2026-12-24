#include "search.h"
#include "signals.h"
#include <iostream>
#include <dirent.h>
#include <sys/stat.h>
using namespace std;

static bool isDirectory(const string& path,const struct dirent* ent){
    if(ent->d_type!=DT_UNKNOWN)return ent->d_type==DT_DIR;
    // Some file systems don't fill in d_type.
    struct stat st;
    return lstat(path.c_str(),&st)==0&&S_ISDIR(st.st_mode);
}

static bool doSearch(const string& dir,const string& target){
    DIR* dp=opendir(dir.c_str());
    if(!dp) return false;
    struct dirent* ent;
    bool found=false;
    while(!found&&!interrupted&&(ent=readdir(dp))!=nullptr){
        string entryName=ent->d_name;
        if(entryName=="."||entryName=="..") continue;
        string subPath=dir+"/"+entryName;
        found=entryName==target||(isDirectory(subPath,ent)&&doSearch(subPath,target));
    }
    closedir(dp);
    return found;
}

void SEARCH::handleSearch(const vector<string>& args){
    if(args.size()!=2){cerr<<"Usage: search <filename_or_folder>"<<endl;return;}
    bool found=doSearch(".",args[1]);
    if(interrupted){cout<<endl;return;}
    cout<<(found?"True":"False")<<endl;
}
