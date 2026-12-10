#include "tokenizer.h"
#include <sstream>
#include <iostream>
#include <cstdio>
using namespace std;

bool checkquote(istringstream &Stream, string &Word, char q)
{
    Word = Word.substr(1);  
    while (Word.empty() || Word[Word.size() - 1] != q)
    {
        
        String w ;
        if (!(Stream >> w)) return false;
         Word += " " + w;
    }
    Word = Word.substr(0, Word.size() - 1);
    return true;
}


std::vector<Token> tokenize(const std::string &input)
{
    std::vector<Token> tokens;
    std::istringstream stream(input);
    std::string word;
    

    while (stream >> word)
    {
        Token token;
        token.q = false;

        if (word[0] == '"' || word[0] == '\''){
        if (!checkquote(stream, word,word[0]))
        {
            fprintf(stderr, "syntax error: missing closing quote\n");
            tokens.clear();
            break;
        }
        token.type = TOKEN_ARGUMENT;
        token.q = true;
        
        }

        else if (word == "|")
            token.type = TOKEN_PIPE;
        else if (word == ">")
            token.type = TOKEN_REDIRECT;
        else if (word == ">>")
            token.type = TOKEN_APPEND;
        else if (word == "<")
            token.type = TOKEN_INPUT;
        else if (word == "&")
            token.type = TOKEN_BACKGROUND;
        else if (word == "2>")
            token.type = TOKEN_ERROR;
        else if (word == ">>&")
            token.type = TOKEN_REDIRECT_AND_ERROR;
        else
            {
                if (!tokens.empty())
                {
                    Token &prev = tokens.back();
                    if (prev.type == TOKEN_REDIRECT ||
                        prev.type == TOKEN_APPEND ||
                        prev.type == TOKEN_INPUT ||
                        prev.type == TOKEN_ERROR || 
                        prev.type == TOKEN_REDIRECT_AND_ERROR ||
                        prev.type == TOKEN_COMMAND || 
                        prev.type == TOKEN_ARGUMENT || 
                        word[0] == '-' ||
                        word.find('/') != std::string::npos ||
                        word.find('.') != std::string::npos

                    )
                    {
                        token.type = TOKEN_ARGUMENT;
                    }
                    else
                    {
                        token.type = TOKEN_COMMAND;
                    }
                }
                else
                {
                    token.type = TOKEN_COMMAND;
                }
            }

        token.value = word;
        tokens.push_back(token);
    }

    tokens.push_back({TOKEN_EOF,false, ""});
    return tokens;
}

