#include "user.h"
#include <climits>
#include <cstdlib>
#include <unistd.h>
#include <pwd.h>
using namespace std;

// Empty if the current directory can't be read (e.g. it was deleted).
string currentDir(){
    char* cwd=getcwd(nullptr,0);
    if(!cwd)return "";
    string result=cwd;
    free(cwd);
    return result;
}

string buildPrompt(const string& shell_home){
    char hostname[1024];
    if(gethostname(hostname,sizeof(hostname))!=0)hostname[0]='\0';
    hostname[sizeof(hostname)-1]='\0';

    struct passwd* pw=getpwuid(getuid());
    string username=pw?pw->pw_name:to_string(getuid());

    string dir=currentDir();
    if(dir.empty())dir="?";
    else if(dir==shell_home)dir="~";
    else if(dir.find(shell_home+"/")==0)dir.replace(0,shell_home.size(),"~");

    return username+"@"+hostname+":"+dir+" > ";
}
