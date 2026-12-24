#pragma once
#ifndef SEMANALIZATOR_H
#define SEMANALIZATOR_H

#include <fstream>
#include "syntanalizator.h"
#include "hashtable.h"

enum VarType {
    TYPE_UNKNOWN,
    TYPE_INTEGER,
    TYPE_REAL
};

class SemanticAnalyzer {
private:
    TreeNode* root;
    std::ofstream& outFile;
    Hashtab& hashtab;
    int errorCount;

    void addSymbol(const char* name, VarType type, int line);
    VarType findSymbol(const char* name, int line);
    VarType checkExpr(TreeNode* exprNode);
    VarType checkSimpleExpr(TreeNode* simpleNode);
    const char* typeToStr(VarType t);
    void reportError(int line, const char* msg);

public:
    SemanticAnalyzer(TreeNode* treeRoot, std::ofstream& out, Hashtab& ht);
    ~SemanticAnalyzer();
    void analyze();
};

#endif