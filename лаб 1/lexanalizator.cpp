#include "lexanalizator.h"

Lexanalyzer::Lexanalyzer(std::ifstream& input, Hashtab& table)
    : inFile(input), hashTable(table), curLine(1), curColumn(0), isEof(false) {
    nextChar();
}

void Lexanalyzer::nextChar() {
    if (inFile.get(curChar)) {
        if (curChar == '\n') {
            curLine++;
            curColumn = 1;
        }
        else {
            curColumn++;
        }
    }
    else {
        isEof = true;
        curChar = '\0';
    }
}

bool Lexanalyzer::isLetter(char c) const {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool Lexanalyzer::isDigit(char c) const {
    return c >= '0' && c <= '9';
}

bool Lexanalyzer::eqStr(const char* a, const char* b) const {
    for (int i = 0; ; ++i) {
        if (a[i] != b[i]) return false;
        if (a[i] == '\0') return true;
    }
}

void Lexanalyzer::copyStr(char* dst, const char* src, int maxLen) const {
    int i = 0;
    for (; i < maxLen - 1 && src[i] != '\0'; ++i) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

MyTokenType Lexanalyzer::getKeywordType(const char* str) const {
    if (eqStr(str, "PROGRAM")) return MY_TOKEN_PROGRAM;
    if (eqStr(str, "BEGIN"))   return MY_TOKEN_BEGIN;
    if (eqStr(str, "END"))     return MY_TOKEN_END;
    if (eqStr(str, "INTEGER")) return MY_TOKEN_INTEGER;
    if (eqStr(str, "REAL"))    return MY_TOKEN_REAL;
    if (eqStr(str, "CALL"))    return MY_TOKEN_CALL;
    return MY_TOKEN_IDENTIFIER;
}

Token Lexanalyzer::getNextToken() {
    Token token;
    token.line = curLine;
    token.column = curColumn;
    token.type = MY_TOKEN_UNKNOWN;
    token.text[0] = '\0';
    token.hashIndex = -1;

    for (; !isEof && (curChar == ' ' || curChar == '\t' || curChar == '\r' || curChar == '\n'); ) {
        nextChar();
        token.line = curLine;
        token.column = curColumn;
    }

    if (isEof) {
        token.type = MY_TOKEN_END_OF_FILE;
        copyStr(token.text, "EOF", 4);
        return token;
    }

    if (isLetter(curChar)) {
        int idx = 0;
        for (; !isEof && (isLetter(curChar) || isDigit(curChar)); ) {
            if (idx < MY_MAX_TOKEN_LEN - 1) token.text[idx++] = curChar;
            nextChar();
        }
        token.text[idx] = '\0';
        token.type = getKeywordType(token.text);
        token.hashIndex = hashTable.insertOrGet(token.text, token.type);
        return token;
    }

    if (isDigit(curChar)) {
        int idx = 0;
        bool startsZero = (curChar == '0');
        for (; !isEof && isDigit(curChar); ) {
            if (idx < MY_MAX_TOKEN_LEN - 1) token.text[idx++] = curChar;
            nextChar();
        }

        if (!isEof && curChar == '.') {
            if (idx < MY_MAX_TOKEN_LEN - 1) token.text[idx++] = curChar;
            nextChar();
            if (!isDigit(curChar)) {
                token.type = MY_TOKEN_UNKNOWN;
            }
            else {
                for (; !isEof && isDigit(curChar); ) {
                    if (idx < MY_MAX_TOKEN_LEN - 1) token.text[idx++] = curChar;
                    nextChar();
                }
                if (startsZero && token.text[1] != '.') token.type = MY_TOKEN_UNKNOWN;
                else token.type = MY_TOKEN_REAL_CONST;
            }
        }
        else {
            if (startsZero && idx > 1) token.type = MY_TOKEN_UNKNOWN;
            else token.type = MY_TOKEN_INT_CONST;
        }
        token.text[idx] = '\0';

        if (token.type != MY_TOKEN_UNKNOWN) {
            token.hashIndex = hashTable.insertOrGet(token.text, token.type);
        }
        return token;
    }

    if (curChar == '=' || curChar == '+' || curChar == '-' ||
        curChar == ',' || curChar == '(' || curChar == ')') {
        token.text[0] = curChar;
        token.text[1] = '\0';
        if (curChar == '=' || curChar == '+' || curChar == '-') token.type = MY_TOKEN_OPERATOR;
        else token.type = MY_TOKEN_DELIMITER;
        token.hashIndex = hashTable.insertOrGet(token.text, token.type);
        nextChar();
        return token;
    }

    token.text[0] = curChar;
    token.text[1] = '\0';
    token.type = MY_TOKEN_UNKNOWN;
    nextChar();
    return token;
}