#include<cstdlib>
#include<cstdio>
#include<iostream>
#include<string>
#include<vector>
#include<readline/readline.h>
#include<readline/history.h>

#include"parser.h"
#include"user.h"
#include"signals.h"
#include"commands.h"
#include"fg.h"
#include"io.h"
#include"pipes.h"
#include"auto.h"

using namespace std;

string history_file;

void runLine(const string& line){
    vector<Pipeline> jobs;
    string error;
    if(!Parser::parse(line,jobs,error)){
        cerr<<"syntax error: "<<error<<endl;
        return;
    }
    interrupted=0;
    for(const auto& job:jobs){
        if(interrupted)break;
        const Command& first=job.commands[0];
        // A lone built-in runs in the shell itself so that cd and exit take effect.
        if(job.commands.size()==1&&!job.background&&!first.argv.empty()&&customCommands::isBuiltin(first.argv[0]))
            IO::runBuiltin(first);
        else Pipes::run(job);
    }
}

void operate(const string& shell_home){
    SYSCMD::reapBackground();
    string prompt=buildPrompt(shell_home);
    interrupted=0;
    rl_done=0; // still set from the previous line otherwise
    atPrompt=1;
    char* input=readline(prompt.c_str());
    atPrompt=0;
    if(!input){cout<<endl;exit(0);}
    string line(input);
    free(input);
    if(interrupted){
        // Ctrl-C right after Enter: it may have cut short readline's reset of
        // the terminal, so finish that and don't run the command.
        SYSCMD::restoreTerminal();
        cout<<endl;
        return;
    }
    if(line.find_first_not_of(" \t")==string::npos)return;

    add_history(line.c_str());
    write_history(history_file.c_str());
    runLine(line);
}

int main(){
    SYSCMD::init();
    setupAutocomplete();

    string shell_home=currentDir();
    history_file=shell_home+"/.myshell_history";

    cout<<R"(
     _           _
  __| | __ _ ___| |__
 / _` |/ _` / __| '_ \
| (_| | (_| \__ \ | | |
 \__,_|\__,_|___/_| |_|

    )"<<endl;

    using_history();
    stifle_history(20);
    read_history(history_file.c_str());

    while(true)operate(shell_home);
}
