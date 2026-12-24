#include <iostream>
#include <fstream>
#include "hashtable.h"
#include "lexanalizator.h"
#include "syntanalizator.h"
#include "semanalizator.h"

using namespace std;

int main() {
    ifstream inFile("input.txt");
    if (!inFile.is_open()) { cerr << "Error input" << endl; return 1; }

    ofstream outFile("output.txt");
    if (!outFile.is_open()) { cerr << "Error output" << endl; return 1; }

    Hashtab hashtab;
    Lexanalyzer lexer(inFile, hashtab);

    SyntaxAnalyzer synt(lexer, outFile);
    TreeNode* treeRoot = synt.parse();

    SemanticAnalyzer sem(treeRoot, outFile, hashtab);
    sem.analyze();

    delete treeRoot;

    hashtab.dump(outFile);

    inFile.close();
    outFile.close();
    cout << " ok " << endl;
    return 0;
}