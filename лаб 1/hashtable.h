#pragma once
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <fstream>

const int MY_MAX_TOKEN_LEN = 256;
const int MY_TABLE_SIZE = 101;

enum MyTokenType {
    MY_TOKEN_KEYWORD,
    MY_TOKEN_IDENTIFIER,
    MY_TOKEN_INT_CONST,
    MY_TOKEN_REAL_CONST,
    MY_TOKEN_OPERATOR,
    MY_TOKEN_DELIMITER,
    MY_TOKEN_UNKNOWN,
    MY_TOKEN_END_OF_FILE,
    MY_TOKEN_PROGRAM,
    MY_TOKEN_BEGIN,
    MY_TOKEN_END,
    MY_TOKEN_INTEGER,
    MY_TOKEN_REAL,
    MY_TOKEN_CALL
};

const char* tokenTypeToStr(MyTokenType type);

struct MyHashNode {
    char lexeme[MY_MAX_TOKEN_LEN];
    MyTokenType type;
    bool isOccupied;
    int semType;
};

class Hashtab {
private:
    MyHashNode table[MY_TABLE_SIZE];
    unsigned int calcHash(const char* str) const;
    bool eqStr(const char* a, const char* b) const;
    void copyStr(char* dst, const char* src, int maxLen) const;

public:
    Hashtab();
    int insertOrGet(const char* lexeme, MyTokenType type);
    int findIndex(const char* lexeme) const;
    bool isDeclared(const char* lexeme) const;
    int getSemType(const char* lexeme) const;
    void setSemType(const char* lexeme, int semType);
    void dump(std::ofstream& outFile) const;
};

#endif