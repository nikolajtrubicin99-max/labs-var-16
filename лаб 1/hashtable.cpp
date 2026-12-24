#include "hashtable.h"

const char* tokenTypeToStr(MyTokenType type) {
    switch (type) {
    case MY_TOKEN_KEYWORD:     return "KEYWORD";
    case MY_TOKEN_IDENTIFIER:  return "IDENTIFIER";
    case MY_TOKEN_INT_CONST:   return "INT_CONST";
    case MY_TOKEN_REAL_CONST:  return "REAL_CONST";
    case MY_TOKEN_OPERATOR:    return "OPERATOR";
    case MY_TOKEN_DELIMITER:   return "DELIMITER";
    case MY_TOKEN_UNKNOWN:     return "ERROR_UNKNOWN_CHAR";
    case MY_TOKEN_END_OF_FILE: return "EOF";
    case MY_TOKEN_PROGRAM:     return "PROGRAM";
    case MY_TOKEN_BEGIN:       return "BEGIN";
    case MY_TOKEN_END:         return "END";
    case MY_TOKEN_INTEGER:     return "INTEGER";
    case MY_TOKEN_REAL:        return "REAL";
    case MY_TOKEN_CALL:        return "CALL";
    }
    return "UNKNOWN";
}

unsigned int Hashtab::calcHash(const char* str) const {
    unsigned int h = 0;
    for (int i = 0; str[i] != '\0'; ++i) {
        h = (h * 31) + static_cast<unsigned char>(str[i]);
    }
    return h % MY_TABLE_SIZE;
}

bool Hashtab::eqStr(const char* a, const char* b) const {
    for (int i = 0; ; ++i) {
        if (a[i] != b[i]) return false;
        if (a[i] == '\0') return true;
    }
}

void Hashtab::copyStr(char* dst, const char* src, int maxLen) const {
    int i = 0;
    for (; i < maxLen - 1 && src[i] != '\0'; ++i) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

Hashtab::Hashtab() {
    for (int i = 0; i < MY_TABLE_SIZE; ++i) {
        table[i].isOccupied = false;
        table[i].lexeme[0] = '\0';
        table[i].semType = 0;
    }
}

int Hashtab::findIndex(const char* lexeme) const {
    unsigned int idx = calcHash(lexeme);
    for (int i = 0; i < MY_TABLE_SIZE; ++i) {
        if (!table[idx].isOccupied) return -1;
        if (eqStr(table[idx].lexeme, lexeme)) return static_cast<int>(idx);
        idx = (idx + 1) % MY_TABLE_SIZE;
    }
    return -1;
}

int Hashtab::insertOrGet(const char* lexeme, MyTokenType type) {
    unsigned int start = calcHash(lexeme);
    unsigned int idx = start;
    for (int i = 0; i < MY_TABLE_SIZE; ++i) {
        if (!table[idx].isOccupied) break;
        if (eqStr(table[idx].lexeme, lexeme)) return static_cast<int>(idx);
        idx = (idx + 1) % MY_TABLE_SIZE;
    }
    idx = start;
    for (int i = 0; i < MY_TABLE_SIZE; ++i) {
        if (!table[idx].isOccupied) {
            copyStr(table[idx].lexeme, lexeme, MY_MAX_TOKEN_LEN);
            table[idx].type = type;
            table[idx].isOccupied = true;
            return static_cast<int>(idx);
        }
        idx = (idx + 1) % MY_TABLE_SIZE;
    }
    return -1;
}

bool Hashtab::isDeclared(const char* lexeme) const {
    int idx = findIndex(lexeme);
    return idx != -1 && table[idx].semType != 0;
}

int Hashtab::getSemType(const char* lexeme) const {
    int idx = findIndex(lexeme);
    if (idx == -1) return 0;
    return table[idx].semType;
}

void Hashtab::setSemType(const char* lexeme, int semType) {
    int idx = findIndex(lexeme);
    if (idx != -1) table[idx].semType = semType;
}

void Hashtab::dump(std::ofstream& outFile) const {
    outFile << " HASH TABLE " << std::endl;
    outFile << "Token Type | Lexeme | Index in Hash Table" << std::endl;
    for (int i = 0; i < MY_TABLE_SIZE; ++i) {
        if (table[i].isOccupied) {
            outFile << tokenTypeToStr(table[i].type) << " | "
                << table[i].lexeme << " | "
                << i << std::endl;
        }
    }
}