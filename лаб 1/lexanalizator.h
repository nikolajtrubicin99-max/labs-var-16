#pragma once
#ifndef LEXANALIZATOR_H
#define LEXANALIZATOR_H

#include <fstream>
#include "hashtable.h"

using namespace std;

struct Token {
    MyTokenType type;
    char text[MY_MAX_TOKEN_LEN];
    int line;
    int column;
    int hashIndex;
};

class Lexanalyzer {
private:
    ifstream& inFile;
    char curChar;
    int curLine;
    int curColumn;
    bool isEof;
    Hashtab& hashTable;

    void nextChar();
    bool isLetter(char c) const;
    bool isDigit(char c) const;
    bool eqStr(const char* a, const char* b) const;
    void copyStr(char* dst, const char* src, int maxLen) const;
    MyTokenType getKeywordType(const char* str) const;

public:
    Lexanalyzer(ifstream& input, Hashtab& table);
    Token getNextToken();
};

#endif