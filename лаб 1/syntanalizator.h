#pragma once
#ifndef SYNTANALIZATOR_H
#define SYNTANALIZATOR_H

#include <fstream>
#include "hashtable.h"
#include "lexanalizator.h"

struct TreeNode {
    char nodeName[128];
    Token token;
    bool isToken;
    TreeNode** children;
    int childCount;
    int capacity;
    bool hasError;

    TreeNode(const char* name);
    ~TreeNode();
    void addChild(TreeNode* child);
};

class SyntaxAnalyzer {
private:
    Lexanalyzer& lexer;
    Token curToken;
    Token nextToken;
    std::ofstream& outFile;
    int errorCount;

    Token* curPtr();
    void advance();
    bool match(MyTokenType type);
    bool reportError(const char* expected);
    void sync();

    TreeNode* parseProgram();
    TreeNode* parseBegin();
    TreeNode* parseEnd();
    TreeNode* parseDescriptions();
    TreeNode* parseDesc();
    TreeNode* parseType();
    TreeNode* parseVarList();
    TreeNode* parseOperators();
    TreeNode* parseOp();
    TreeNode* parseSimpleExpr();
    TreeNode* parseExpr();
    TreeNode* parseId();
    TreeNode* parseConst();

    void printTree(TreeNode* node, int level);

public:
    SyntaxAnalyzer(Lexanalyzer& lex, std::ofstream& out);
    ~SyntaxAnalyzer();
    TreeNode* parse();
};

#endif