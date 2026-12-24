#include "parser.h"
#include <cstdlib>
using namespace std;

static bool isSpace(char c){return c==' '||c=='\t'||c=='\n'||c=='\r';}
static bool isOperatorChar(char c){return c=='|'||c==';'||c=='&'||c=='<'||c=='>';}

bool Parser::tokenize(const string& line,vector<Token>& tokens,string& error){
    size_t i=0,n=line.size();
    while(i<n){
        char c=line[i];
        if(isSpace(c)){i++;continue;}
        if(isOperatorChar(c)){
            if(c=='>'&&i+1<n&&line[i+1]=='>'){tokens.push_back({">>",true});i+=2;}
            else{tokens.push_back({string(1,c),true});i++;}
            continue;
        }

        string word;
        bool quoted=false;
        if(c=='~'&&(i+1==n||line[i+1]=='/'||isSpace(line[i+1])||isOperatorChar(line[i+1]))){
            const char* home=getenv("HOME");
            word=home?home:"~";
            i++;
        }
        while(i<n&&!isSpace(line[i])&&!isOperatorChar(line[i])){
            c=line[i];
            if(c=='\''||c=='"'){
                quoted=true;
                i++;
                while(i<n&&line[i]!=c){
                    if(c=='"'&&line[i]=='\\'&&i+1<n&&(line[i+1]=='"'||line[i+1]=='\\'))i++;
                    word+=line[i++];
                }
                if(i==n){error=string("unclosed ")+c;return false;}
                i++;
            }else if(c=='\\'){
                quoted=true;
                if(i+1==n){error="nothing after \\";return false;}
                word+=line[i+1];
                i+=2;
            }else{
                word+=c;
                i++;
            }
        }
        // "2>file" would otherwise be read as the argument "2" and ">file".
        if(!quoted&&i<n&&(line[i]=='<'||line[i]=='>')&&word.find_first_not_of("0123456789")==string::npos){
            error="redirecting a numbered descriptor ("+word+line[i]+") is not supported";
            return false;
        }
        tokens.push_back({word,false});
    }
    return true;
}

bool Parser::parse(const string& line,vector<Pipeline>& result,string& error){
    result.clear();
    vector<Token> tokens;
    if(!tokenize(line,tokens,error))return false;

    Pipeline job;
    Command cmd;
    auto isEmpty=[](const Command& c){return c.argv.empty()&&c.inputFile.empty()&&c.outputFile.empty();};

    for(size_t i=0;i<tokens.size();i++){
        const string& t=tokens[i].text;
        if(!tokens[i].isOperator){cmd.argv.push_back(t);continue;}

        if(t=="<"||t==">"||t==">>"){
            if(i+1==tokens.size()||tokens[i+1].isOperator||tokens[i+1].text.empty()){
                error="expected a file name after "+t;
                return false;
            }
            const string& file=tokens[++i].text;
            if(t=="<")cmd.inputFile=file;
            else{cmd.outputFile=file;cmd.append=(t==">>");}
        }else if(t=="|"){
            if(isEmpty(cmd)){error="expected a command before |";return false;}
            job.commands.push_back(cmd);
            cmd=Command();
        }else{ // ';' or '&'
            if(isEmpty(cmd)){
                if(!job.commands.empty()){error="expected a command after |";return false;}
                if(t=="&"){error="expected a command before &";return false;}
                continue; // stray ';'
            }
            if(t=="&"&&i+1<tokens.size()&&tokens[i+1].isOperator&&tokens[i+1].text!=";"){
                error="unexpected "+tokens[i+1].text+" after &";
                return false;
            }
            job.commands.push_back(cmd);
            job.background=(t=="&");
            result.push_back(job);
            job=Pipeline();
            cmd=Command();
        }
    }
    if(!isEmpty(cmd)){
        job.commands.push_back(cmd);
        result.push_back(job);
    }else if(!job.commands.empty()){
        error="expected a command after |";
        return false;
    }
    return true;
}
