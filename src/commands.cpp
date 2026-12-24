#include "commands.h"
#include "ls.h"
#include "pinfo.h"
#include "search.h"
#include "user.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <unistd.h>
#include <readline/history.h>

using namespace std;

const vector<string>& customCommands::builtins(){
    static const vector<string> names={"pwd","exit","cd","echo","ls","pinfo","search","history"};
    return names;
}

bool customCommands::isBuiltin(const string& cmd){
    return find(builtins().begin(),builtins().end(),cmd)!=builtins().end();
}

string customCommands::prevDir="";

static void changeDir(const vector<string>& s){
    if(s.size()>2){cerr<<"cd: too many arguments"<<endl;return;}
    string target;
    if(s.size()==1){
        const char* home=getenv("HOME");
        if(!home){cerr<<"cd: HOME is not set"<<endl;return;}
        target=home;
    }else if(s[1]=="-"){
        if(customCommands::prevDir.empty()){cerr<<"cd: no previous directory set"<<endl;return;}
        target=customCommands::prevDir;
    }else target=s[1];

    string current=currentDir();
    if(chdir(target.c_str())==-1)cerr<<"cd: "<<target<<": "<<strerror(errno)<<endl;
    else if(!current.empty())customCommands::prevDir=current;
}

static void showHistory(const vector<string>& s){
    int num=10;
    if(s.size()>1){
        // The history never holds more than 20 lines, so a few digits are plenty.
        if(s.size()>2||s[1].empty()||s[1].size()>6||s[1].find_first_not_of("0123456789")!=string::npos){
            cerr<<"Usage: history [n]"<<endl;
            return;
        }
        num=stoi(s[1]);
    }
    HIST_ENTRY** list=history_list();
    if(!list)return;
    for(int i=max(0,history_length-num);i<history_length;i++)cout<<i+1<<" "<<list[i]->line<<endl;
}

void customCommands::cmd(const vector<string>& s){
    if(s.empty())return;
    if(s[0]=="pwd"){
        string dir=currentDir();
        if(dir.empty())cerr<<"pwd: "<<strerror(errno)<<endl;
        else cout<<dir<<endl;
    }
    else if(s[0]=="exit"){cout<<"Shell is going to exit"<<endl;exit(0);}
    else if(s[0]=="cd")changeDir(s);
    else if(s[0]=="echo"){
        for(size_t i=1;i<s.size();i++){cout<<s[i];if(i!=s.size()-1)cout<<" ";}
        cout<<endl;
    }
    else if(s[0]=="ls")LS::run(s);
    else if(s[0]=="pinfo")PINFO::handlePinfo(s);
    else if(s[0]=="search")SEARCH::handleSearch(s);
    else if(s[0]=="history")showHistory(s);
}
