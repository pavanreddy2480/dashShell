#include"auto.h"
#include"commands.h"
#include<cstdio>
#include<cstdlib>
#include<cstring>
#include<sstream>
#include<string>
#include<vector>
#include<dirent.h>
#include<sys/stat.h>
#include<unistd.h>
#include<readline/readline.h>
using namespace std;

static bool isProgram(const string& path){
    struct stat st;
    return stat(path.c_str(),&st)==0&&S_ISREG(st.st_mode)&&access(path.c_str(),X_OK)==0;
}

static vector<string> collectCommands(const string& prefix){
    vector<string> results;
    for(const auto& name:customCommands::builtins())
        if(name.rfind(prefix,0)==0)results.push_back(name);

    const char* pathEnv=getenv("PATH");
    if(!pathEnv)return results;
    stringstream ss(pathEnv);
    string dir;
    while(getline(ss,dir,':')){
        DIR* dp=opendir(dir.c_str());
        if(!dp)continue;
        struct dirent* ent;
        while((ent=readdir(dp))!=NULL){
            string name(ent->d_name);
            if(name.rfind(prefix,0)==0&&isProgram(dir+"/"+name))results.push_back(name);
        }
        closedir(dp);
    }
    return results; // readline removes duplicates
}

static char* commandGenerator(const char* text,int state){
    static vector<string> candidates;
    static size_t idx;
    if(state==0){
        candidates=collectCommands(text);
        idx=0;
    }
    if(idx<candidates.size())return strdup(candidates[idx++].c_str());
    return NULL;
}

// True if the word starting at `start` is the first word of a command.
static bool isCommandPosition(int start){
    int i=start-1;
    while(i>=0&&(rl_line_buffer[i]==' '||rl_line_buffer[i]=='\t'))i--;
    return i<0||strchr("|;&",rl_line_buffer[i])!=NULL;
}

char** myCompletion(const char* text,int start,int /*end*/){
    // Returning NULL falls back to readline's file name completion, which
    // understands paths such as src/sh and ~/no.
    if(strchr(text,'/')||text[0]=='~'||!isCommandPosition(start))return NULL;
    rl_attempted_completion_over=1;
    return rl_completion_matches(text,commandGenerator);
}

void setupAutocomplete(){
    rl_attempted_completion_function=myCompletion;
}
