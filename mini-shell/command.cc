/*
 * 
 *
 * Template file.
 * You will need to add more code here to execute the command table.
 *
 * NOTE: You are responsible for fixing any bugs this code may have!
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <glob.h>
#include <wordexp.h>
#include <vector>
#include <string>
#include <cctype>
#include <iostream>
#include <sstream>
#include "command.h"
#include "tokenizer.h"
#include <errno.h> 

using namespace std ;

SimpleCommand::SimpleCommand()
{
    _numberOfAvailableArguments = 5;
    _numberOfArguments = 0;
    _arguments = (char **)malloc(_numberOfAvailableArguments * sizeof(char *));
}

void SimpleCommand::insertArgument(char *argument)
{
    if (_numberOfAvailableArguments == _numberOfArguments + 1)
    {
        _numberOfAvailableArguments *= 2;
        _arguments = (char **)realloc(_arguments,
                                      _numberOfAvailableArguments * sizeof(char *));
    }

    _arguments[_numberOfArguments] = argument;
    _arguments[_numberOfArguments + 1] = NULL;

    _numberOfArguments++;
}


///////////////// 2nd error i found ////////////// 5th error here also /////////////
//2- I use _numberOfAvailableSimpleCommands instaed of  move _numberOfSimpleCommands above bec the code make use approach of separate the 2 vars
//5- forget to initialize some vals in the headers as _append and _out_error
Command::Command()
{
    _numberOfAvailableSimpleCommands = 1;
    _simpleCommands = (SimpleCommand **)
        malloc(_numberOfAvailableSimpleCommands * sizeof(SimpleCommand *));

    _numberOfSimpleCommands = 0;
    _outFile = 0;
    _inputFile = 0;
    _errFile = 0;
    _background = 0;
    _append=0;
    _out_error=0;
}

void Command::insertSimpleCommand(SimpleCommand *simpleCommand)
{
    if (_numberOfAvailableSimpleCommands == _numberOfSimpleCommands)
    {
        _numberOfAvailableSimpleCommands *= 2;
        _simpleCommands = (SimpleCommand **)realloc(_simpleCommands,
            _numberOfAvailableSimpleCommands * sizeof(SimpleCommand *));
    }

    _simpleCommands[_numberOfSimpleCommands] = simpleCommand;
    _numberOfSimpleCommands++;
}

///////////// 4th error i found ///////////////6th error also here/////
//4- as i say in line 34
//as error number 5
void Command::clear()
{
    for (int i = 0; i < _numberOfSimpleCommands; i++)
    {
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++)
        {
            free(_simpleCommands[i]->_arguments[j]);
        }

        free(_simpleCommands[i]->_arguments);
        delete _simpleCommands[i];
    }

    if (_outFile)
    {
        free(_outFile);
    }

    if (_inputFile)
    {
        free(_inputFile);
    }

    if (_errFile)
    {
        free(_errFile);
    }

    _numberOfSimpleCommands = 0;
    _outFile = 0;
    _inputFile = 0;
    _errFile = 0;
    _background = 0;
    _append =0;
    _out_error=0;

}
// there is samll error i see here not error but must be handled for cleaner version, add new line after each simplecommand run
void Command::print()
{
    printf("\n\n");
    printf("              COMMAND TABLE                \n");
    printf("\n");
    printf("  #   Simple Commands\n");
    printf("  --- ----------------------------------------------------------\n");

    for (int i = 0; i < _numberOfSimpleCommands; i++)
    {
        printf("  %-3d ", i);
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++)
        {
            printf("\"%s\" \t", _simpleCommands[i]->_arguments[j]);
        }
         printf("\n");
    }

    printf("\n\n");
    printf("  Output       Input        Error        Err&Out       Background\n");
    printf("  ------------ ------------ ------------ ------------ ------------\n");
    printf("  %-12s %-12s %-12s %-12s %-12s\n", _outFile ? _outFile : "default",
           _inputFile ? _inputFile : "default", _errFile ? _errFile : "default", _out_error == 1 ? _errFile : "default"
           ,_background ? "YES" : "NO");
    printf("\n\n");
}


///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
vector<string> Wildcard(string &word)
{
    vector<string> words;

    bool haswild = false;
    for (size_t k = 0; k < word.size(); k++)
        if (word[k] == '*' || word[k] == '?') 
           haswild = true;
    if (!haswild) { words.push_back(word); return words; }

    glob_t g;
    if (glob(word.c_str(), 0, NULL, &g) == 0) {
        for (size_t k = 0; k < g.gl_pathc; k++) words.push_back(g.gl_pathv[k]);
    }
    else words.push_back(word);
    globfree(&g);
    return words;
}

void parse(vector<Token> &tokens)
{
    Command &cmd = Command::_currentCommand;
    SimpleCommand *simple = new SimpleCommand(); // any new in c++ must deleted not freed , and the alloc -> freed not deleted

    string error = "";

    for (size_t i = 0; i < tokens.size() && error == ""; i++){
        Token &tok = tokens[i];

       if (tok.type == TOKEN_EOF) break;

        else if (tok.type == TOKEN_COMMAND || tok.type == TOKEN_ARGUMENT){
                vector<string> words;
                if (tok.quoted) words.push_back(tok.value);  
                else words = Wildcard(tok.value);  
                for (size_t k = 0; k < words.size(); k++) simple->insertArgument(strdup(words[k].c_str()));
        }

       
        else if (tok.type == TOKEN_PIPE){
            if (simple->_numberOfArguments == 0)  error = "missing command before '|'";
            else if (cmd._outFile != NULL) error = "Wrong output redirection  ('>' must come after last '|')";
            else {cmd.insertSimpleCommand(simple);   simple = new SimpleCommand();}
        }

        else if (tok.type == TOKEN_BACKGROUND) {
            if (i + 1 < tokens.size() && tokens[i + 1].type != TOKEN_EOF)
             error = "'&' must be at end of command";
            else cmd._background = 1;
        }

        else
        {
            if (i + 1 >= tokens.size()) error = "missing file name after '" + tok.value + "'";//size dont start at zero se say whole size
            else {
                Token &next = tokens[i + 1];
                if (next.type != TOKEN_ARGUMENT) error = "missing file name after '" + tok.value + "'";
                else{
                if (tok.type == TOKEN_INPUT)
                {
                    if (cmd._inputFile != NULL) error = "there is who read from stdin before it";
                    else if (cmd._numberOfSimpleCommands > 0) error = "'<' must be in first command to prevent wrong redirection";
                    else cmd._inputFile = strdup(next.value.c_str());
                }
                else if (tok.type == TOKEN_ERROR)
                {
                    if (cmd._errFile != NULL) error = "there is who write from before in it"
                    else cmd._errFile = strdup(next.value.c_str());
                }
                else
                {
                    if (cmd._outFile != NULL) error = "Wrong output redirection ";
                    else if (tok.type == TOKEN_REDIRECT_AND_ERROR && cmd._errFile != NULL) error = "Wrong error redirection ";
                    else
                    {
                        cmd._outFile = strdup(next.value.c_str());
                        if (tok.type == TOKEN_APPEND || tok.type == TOKEN_REDIRECT_AND_ERROR) cmd._append = 1;
                        if (tok.type == TOKEN_REDIRECT_AND_ERROR) {cmd._out_error = 1;cmd._errFile = strdup(next.value.c_str());}
                    }
                }
                i++;  
                }
            }
        }
    }

    if (error == "" && simple->_numberOfArguments == 0 && cmd._numberOfSimpleCommands > 0)  error = "missing command after '|'";
    if (error == "" && simple->_numberOfArguments == 0 && cmd._numberOfSimpleCommands == 0 && tokens.size() > 1) error = "missing command";
    if (error != "")    fprintf(stderr, "myshell: syntax error: %s\n", error.c_str());
    if (error != "" || simple->_numberOfArguments == 0){
        cmd.insertSimpleCommand(simple);
        cmd.clear(); 
        return;
    }

    cmd.insertSimpleCommand(simple);
    cmd.execute();

}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int logfff = -1; 
void handleSigchld(int sig)
{
    int pid;
    int s = errno;
    while ((pid = waitpid(-1, NULL, WNOHANG)) > 0)
    {
        dprintf(logfff, "Child process %d terminated\n", pid);
    }
    errno = s;
}

#include <errno.h> 
void Command::execute()
{
    print();
    int run = 1;   
    if (_numberOfSimpleCommands == 1)
    {
        char *name = _simpleCommands[0]->_arguments[0];

        // exit
        if (strcmp(name, "exit") == 0) {printf("Good bye!!\n");   exit(0);}

        // cd
        if (strcmp(name, "cd") == 0)
        {
            run = 0;   //now we can't fork any thing hahaha
            char *target = NULL;
            if (_simpleCommands[0]->_numberOfArguments == 1) {
               target = getenv("HOME");   
               if (target == NULL) fprintf(stderr, "cd:HOME is not set\n");
            } 
            else if (_simpleCommands[0]->_numberOfArguments == 2) target = _simpleCommands[0]->_arguments[1];
            else fprintf(stderr, "cd: many arguments\n");
            if (target != NULL) {
                if (chdir(target) != 0) 
                fprintf(stderr, "cd: %s: %s\n", target, strerror(errno));// to preven if i want cd to go to out.file so separated channel cd > out
            }
        }
    }

    int inf = -1, outf = -1, errf = -1;
    if (run == 1)
    {
        if (_inputFile != NULL) {inf = open(_inputFile, O_RDONLY);  // < 
            if (inf < 0){
                fprintf(stderr, "myshell: %s: %s\n", _inputFile, strerror(errno));   
                run = 0;//fail
            }
        }

        if (run == 1 && _outFile != NULL){// > and >>
            if (_append == 1)
                outf = open(_outFile, O_WRONLY | O_CREAT | O_APPEND, 0644);
            else
                outf = open(_outFile, O_WRONLY | O_CREAT | O_TRUNC, 0644);             
            if (outf < 0) {
                fprintf(stderr, "myshell: %s: %s\n", _outFile, strerror(errno));   
                run = 0;//fail
            }
        }

       
        if (run == 1 && _out_error == 1) // >>&
            errf = dup(outf);   //from line 317
        else if (run == 1 && _errFile != NULL) {
            errf = open(_errFile, O_WRONLY | O_CREAT | O_TRUNC, 0644);   
            if (errf < 0)
             {
                fprintf(stderr, "myshell: %s: %s\n", _errFile, strerror(errno));   
                run = 0;
            }
        }

        if (run == 0) {
            if (inf != -1) close(inf);   
            if (outf!= -1) close(outf);   
            if (errf!= -1) close(errf);
        }
    }

    if (run == 1)
    {
        fflush(stdout);   
        int prevread = -1, lastpid = -1;   
        int last = _numberOfSimpleCommands - 1;

        for (int i = 0; i <= last; i++)
        {
            int fd[2] = {-1, -1}; 

            if (i < last)
                if (pipe(fd) < 0) {perror("myshell: pipe");break;}
            int pid = fork();
            if (pid < 0)
            {
                perror("myshell: fork");
                if (fd[0] != -1) close(fd[0]);
                if (fd[1] != -1) close(fd[1]);
                break;
            }

            if (pid == 0)
            +{

                if (_background == 0) signal(SIGINT, SIG_DFL);

                if (i == 0)  { if (inf != -1) dup2(inf, 0); }   
                else dup2(prevread, 0);                       

                if (i == last) { if (outf != -1) dup2(outf, 1); }   
                else dup2(fd[1], 1);                 

                if (errf != -1) {dup2(errf, 2);close(errf);}
                if (inf != -1) close(inf);
                if (outf!= -1) close(outf);
                if (prevread != -1) close(prevread);
                if (fd[0] != -1) close(fd[0]);
                if (fd[1] != -1) close(fd[1]);

                execvp(_simpleCommands[i]->_arguments[0], _simpleCommands[i]->_arguments);
                if (errno == ENOENT)
                    fprintf(stderr, "myshell: %s: command not found\n", _simpleCommands[i]->_arguments[0]);
                else 
                    fprintf(stderr, "myshell: %s: %s\n", _simpleCommands[i]->_arguments[0], strerror(errno));
                _exit(1);
            }

            lastpid = pid;

            if (prevread != -1) close(prevread);
            if (fd[1] != -1) close(fd[1]);
            prevread = fd[0];   
        }

        if (prevread != -1) close(prevread);
        if (inf != -1) close(inf);
        if (outf != -1) close(outf);
        if (errf != -1) close(errf);

        if (_background == 0 && lastpid > 0)
        {
            if (waitpid(lastpid, NULL, 0) == lastpid)
                dprintf(logfff, "Child process %d terminated\n", lastpid);
        }
    }

    clear();
    //prompt();
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


///////////// first error i found /////////////
//infinity loop for prompt and it is already has while true
//i prefer to comment prompt instaed of remove while bec when comment the prompt call so i offer work on stack bec we will has addition call for prompt
// by while loop i do same job and is better bec i offer calling the prompt fun 

///////////// 3rd error i found it is not error by it's meaning ////////////
// i move the print inside our loop so it be obivious for the user
void Command::prompt()
{
    std::string input;
    while (true)
    {
        printf("myshell>");
        fflush(stdout);
        if (!getline(cin, input)) break; 
        vector<Token> tokens = tokenize(input);
        parse(tokens);
    }
}

Command Command::_currentCommand;
SimpleCommand *Command::_currentSimpleCommand;

int main()
{
    signal(SIGINT, SIG_IGN);
    logfff = open("log.txt", O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (logfff < 0) 
        perror("myshell: log.txt");
    signal(SIGCHLD, handleSigchld);

    Command::_currentCommand.prompt();
    return 0;
}

