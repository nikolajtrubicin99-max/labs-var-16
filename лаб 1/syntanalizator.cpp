#include "syntanalizator.h"

TreeNode::TreeNode(const char* name) : childCount(0), capacity(4), isToken(false), hasError(false) {
    int i = 0;
    for (; name[i] && i < 127; ++i) nodeName[i] = name[i];
    nodeName[i] = '\0';
    children = new TreeNode * [capacity];
    token.type = MY_TOKEN_UNKNOWN;
    token.text[0] = '\0';
}

TreeNode::~TreeNode() {
    for (int i = 0; i < childCount; ++i) delete children[i];
    delete[] children;
}

void TreeNode::addChild(TreeNode* child) {
    if (childCount >= capacity) {
        capacity *= 2;
        TreeNode** arr = new TreeNode * [capacity];
        for (int i = 0; i < childCount; ++i) arr[i] = children[i];
        delete[] children;
        children = arr;
    }
    children[childCount++] = child;
}

SyntaxAnalyzer::SyntaxAnalyzer(Lexanalyzer& lex, std::ofstream& out)
    : lexer(lex), outFile(out), errorCount(0) {
    curToken = lexer.getNextToken();
    nextToken = lexer.getNextToken();
}

SyntaxAnalyzer::~SyntaxAnalyzer() {}

Token* SyntaxAnalyzer::curPtr() {
    return &curToken;
}

void SyntaxAnalyzer::advance() {
    curToken = nextToken;
    nextToken = lexer.getNextToken();
}

bool SyntaxAnalyzer::match(MyTokenType type) {
    if (curToken.type == type) {
        advance();
        return true;
    }
    return false;
}

bool SyntaxAnalyzer::reportError(const char* expected) {
    errorCount++;
    outFile << "[SYNTAX ERROR] Line " << curToken.line
        << ", Col " << curToken.column
        << ": expected " << expected
        << ", found [" << curToken.text << "]" << std::endl;
    return true;
}

void SyntaxAnalyzer::sync() {
    advance();
    for (; curToken.type != MY_TOKEN_END_OF_FILE &&
        curToken.type != MY_TOKEN_END &&
        curToken.type != MY_TOKEN_IDENTIFIER &&
        curToken.type != MY_TOKEN_PROGRAM &&
        curToken.type != MY_TOKEN_INTEGER &&
        curToken.type != MY_TOKEN_REAL; ) {
        advance();
    }
}

void SyntaxAnalyzer::printTree(TreeNode* node, int level) {
    for (int i = 0; i < level; ++i) outFile << "  ";
    if (node->isToken) {
        outFile << node->nodeName << " -> [" << node->token.text << "]" << std::endl;
    }
    else {
        outFile << node->nodeName << std::endl;
    }
    for (int i = 0; i < node->childCount; ++i) {
        printTree(node->children[i], level + 1);
    }
}

TreeNode* SyntaxAnalyzer::parseProgram() {
    TreeNode* node = new TreeNode("Program");
    node->addChild(parseBegin());
    node->addChild(parseDescriptions());
    node->addChild(parseOperators());
    node->addChild(parseEnd());
    return node;
}

TreeNode* SyntaxAnalyzer::parseBegin() {
    TreeNode* node = new TreeNode("Begin");
    if (match(MY_TOKEN_PROGRAM)) {
        TreeNode* id = parseId();
        if (id) node->addChild(id);
    }
    else {
        node->hasError = reportError("PROGRAM");
        sync();
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseEnd() {
    TreeNode* node = new TreeNode("End");
    if (match(MY_TOKEN_END)) {
        TreeNode* id = parseId();
        if (id) node->addChild(id);
    }
    else {
        node->hasError = reportError("END");
        sync();
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseDescriptions() {
    TreeNode* node = new TreeNode("Descriptions");
    for (; curToken.type == MY_TOKEN_INTEGER || curToken.type == MY_TOKEN_REAL; ) {
        TreeNode* d = parseDesc();
        if (d) node->addChild(d);
        else break;
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseDesc() {
    TreeNode* node = new TreeNode("Descr");
    TreeNode* t = parseType();
    if (t) node->addChild(t);
    TreeNode* vl = parseVarList();
    if (vl) node->addChild(vl);
    return node;
}

TreeNode* SyntaxAnalyzer::parseType() {
    TreeNode* node = new TreeNode("Type");
    if (curToken.type == MY_TOKEN_INTEGER || curToken.type == MY_TOKEN_REAL) {
        node->isToken = true;
        node->token = curToken;
        advance();
    }
    else {
        node->hasError = reportError("INTEGER or REAL");
        sync();
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseVarList() {
    TreeNode* node = new TreeNode("VarList");
    TreeNode* id = parseId();
    if (id) node->addChild(id);
    for (; curToken.type == MY_TOKEN_DELIMITER && curToken.text[0] == ','; ) {
        advance();
        TreeNode* nid = parseId();
        if (nid) node->addChild(nid);
        else break;
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseOperators() {
    TreeNode* node = new TreeNode("Operators");
    for (; curToken.type == MY_TOKEN_IDENTIFIER || curToken.type == MY_TOKEN_CALL; ) {
        TreeNode* op = parseOp();
        if (op) node->addChild(op);
        else break;
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseOp() {
    TreeNode* node = new TreeNode("Op");
    if (curToken.type == MY_TOKEN_CALL) {
        node->isToken = true;
        node->token = curToken;
        advance();
        TreeNode* id = parseId();
        if (id) node->addChild(id);
        if (curToken.type == MY_TOKEN_DELIMITER && curToken.text[0] == '(') advance();
        else {
            node->hasError = reportError("'('");
            sync();
            return node;
        }
        TreeNode* vl = parseVarList();
        if (vl) node->addChild(vl);
        if (curToken.type == MY_TOKEN_DELIMITER && curToken.text[0] == ')') advance();
        else {
            node->hasError = reportError("')'");
            sync();
        }
        return node;
    }
    TreeNode* id = parseId();
    if (id) node->addChild(id);
    if (curToken.type == MY_TOKEN_OPERATOR && curToken.text[0] == '=') advance();
    else {
        node->hasError = reportError("'='");
        sync();
        return node;
    }
    TreeNode* e = parseExpr();
    if (e) node->addChild(e);
    return node;
}

TreeNode* SyntaxAnalyzer::parseSimpleExpr() {
    TreeNode* node = new TreeNode("SimpleExpr");
    if (curToken.type == MY_TOKEN_IDENTIFIER) {
        node->addChild(parseId());
    }
    else if (curToken.type == MY_TOKEN_INT_CONST || curToken.type == MY_TOKEN_REAL_CONST) {
        node->addChild(parseConst());
    }
    else if (curToken.type == MY_TOKEN_DELIMITER && curToken.text[0] == '(') {
        advance();
        node->addChild(parseExpr());
        if (curToken.type == MY_TOKEN_DELIMITER && curToken.text[0] == ')') advance();
        else {
            node->hasError = reportError("')'");
            sync();
        }
    }
    else {
        node->hasError = reportError("Id, Const or '('");
        sync();
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseExpr() {
    TreeNode* node = new TreeNode("Expr");
    node->addChild(parseSimpleExpr());
    for (; curToken.type == MY_TOKEN_OPERATOR && (curToken.text[0] == '+' || curToken.text[0] == '-'); ) {
        TreeNode* op = new TreeNode(curToken.text[0] == '+' ? "+" : "-");
        advance();
        op->addChild(parseExpr());
        node->addChild(op);
        break;
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseId() {
    TreeNode* node = new TreeNode("Id");
    if (curToken.type == MY_TOKEN_IDENTIFIER) {
        node->isToken = true;
        node->token = curToken;
        advance();
    }
    else {
        node->hasError = reportError("Identifier");
        sync();
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parseConst() {
    TreeNode* node = new TreeNode("Const");
    if (curToken.type == MY_TOKEN_INT_CONST || curToken.type == MY_TOKEN_REAL_CONST) {
        node->isToken = true;
        node->token = curToken;
        advance();
    }
    else {
        node->hasError = reportError("Constant");
        sync();
    }
    return node;
}

TreeNode* SyntaxAnalyzer::parse() {
    outFile << "  TREE " << std::endl;
    TreeNode* root = parseProgram();
    printTree(root, 0);
    outFile << " TOTAL SYNTAX ERRORS: " << errorCount << std::endl;
    return root;
}