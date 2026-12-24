#include "semanalizator.h"

static bool eqStr(const char* a, const char* b) {
    for (int i = 0; ; ++i) {
        if (a[i] != b[i]) return false;
        if (a[i] == '\0') return true;
    }
}

SemanticAnalyzer::SemanticAnalyzer(TreeNode* treeRoot, std::ofstream& out, Hashtab& ht)
    : root(treeRoot), outFile(out), hashtab(ht), errorCount(0) {
}

SemanticAnalyzer::~SemanticAnalyzer() {}

const char* SemanticAnalyzer::typeToStr(VarType t) {
    if (t == TYPE_INTEGER) return "INTEGER";
    if (t == TYPE_REAL) return "REAL";
    return "UNKNOWN";
}

void SemanticAnalyzer::reportError(int line, const char* msg) {
    errorCount++;
    outFile << "[SEMANTIC ERROR] Line " << line << ": " << msg << std::endl;
}

void SemanticAnalyzer::addSymbol(const char* name, VarType type, int line) {
    if (hashtab.isDeclared(name)) {
        outFile << "[SEMANTIC ERROR] Line " << line
            << ": Redeclaration of variable [" << name << "]" << std::endl;
        errorCount++;
        return;
    }
    hashtab.insertOrGet(name, MY_TOKEN_IDENTIFIER);
    hashtab.setSemType(name, (int)type);
}

VarType SemanticAnalyzer::findSymbol(const char* name, int line) {
    if (!hashtab.isDeclared(name)) {
        outFile << "[SEMANTIC ERROR] Line " << line
            << ": Undeclared variable [" << name << "]" << std::endl;
        errorCount++;
        return TYPE_UNKNOWN;
    }
    return (VarType)hashtab.getSemType(name);
}

VarType SemanticAnalyzer::checkSimpleExpr(TreeNode* simpleNode) {
    if (!simpleNode || simpleNode->childCount == 0) return TYPE_UNKNOWN;
    TreeNode* child = simpleNode->children[0];
    if (eqStr(child->nodeName, "Id")) {
        if (child->isToken) {
            outFile << child->token.text << " ";
            return findSymbol(child->token.text, child->token.line);
        }
        return TYPE_UNKNOWN;
    }
    if (eqStr(child->nodeName, "Const")) {
        if (child->isToken) {
            outFile << child->token.text << " ";
            if (child->token.type == MY_TOKEN_INT_CONST) return TYPE_INTEGER;
            if (child->token.type == MY_TOKEN_REAL_CONST) return TYPE_REAL;
        }
        return TYPE_UNKNOWN;
    }
    if (eqStr(child->nodeName, "Expr")) {
        return checkExpr(child);
    }
    return TYPE_UNKNOWN;
}

VarType SemanticAnalyzer::checkExpr(TreeNode* exprNode) {
    if (!exprNode || exprNode->childCount == 0) return TYPE_UNKNOWN;
    VarType leftType = checkSimpleExpr(exprNode->children[0]);
    for (int i = 1; i < exprNode->childCount; ++i) {
        TreeNode* opNode = exprNode->children[i];
        if (eqStr(opNode->nodeName, "+") || eqStr(opNode->nodeName, "-")) {
            VarType rightType = checkExpr(opNode->children[0]);
            outFile << opNode->nodeName << " ";
            if (leftType != TYPE_UNKNOWN && rightType != TYPE_UNKNOWN && leftType != rightType) {
                outFile << "[SEMANTIC ERROR]: Type mismatch in expression ("
                    << typeToStr(leftType) << " vs " << typeToStr(rightType) << ")" << std::endl;
                errorCount++;
            }
        }
    }
    return leftType;
}

void SemanticAnalyzer::analyze() {
    if (!root) return;

    TreeNode* beginNode = nullptr;
    TreeNode* descNode = nullptr;
    TreeNode* opNode = nullptr;
    TreeNode* endNode = nullptr;

    for (int i = 0; i < root->childCount; ++i) {
        TreeNode* c = root->children[i];
        if (eqStr(c->nodeName, "Begin")) beginNode = c;
        else if (eqStr(c->nodeName, "Descriptions")) descNode = c;
        else if (eqStr(c->nodeName, "Operators")) opNode = c;
        else if (eqStr(c->nodeName, "End")) endNode = c;
    }

    outFile << " POSTFIX " << std::endl;

    if (beginNode && beginNode->childCount > 0 && beginNode->children[0]->isToken) {
        outFile << "PSTX: PROGRAM " << beginNode->children[0]->token.text << std::endl;
    }

    if (beginNode && endNode && beginNode->childCount > 0 && endNode->childCount > 0) {
        TreeNode* beginId = beginNode->children[0];
        TreeNode* endId = endNode->children[0];
        if (beginId->isToken && endId->isToken) {
            if (!eqStr(beginId->token.text, endId->token.text)) {
                reportError(endId->token.line, "PROGRAM and END names do not match!");
            }
        }
    }

    if (descNode) {
        for (int i = 0; i < descNode->childCount; ++i) {
            TreeNode* descr = descNode->children[i];
            if (descr->childCount >= 2) {
                TreeNode* typeNode = descr->children[0];
                TreeNode* varListNode = descr->children[1];
                VarType vType = TYPE_UNKNOWN;
                if (typeNode->isToken) {
                    if (typeNode->token.type == MY_TOKEN_INTEGER) vType = TYPE_INTEGER;
                    else if (typeNode->token.type == MY_TOKEN_REAL) vType = TYPE_REAL;
                }
                outFile << "PSTX: ";
                for (int j = 0; j < varListNode->childCount; ++j) {
                    TreeNode* idNode = varListNode->children[j];
                    if (idNode->isToken) {
                        outFile << idNode->token.text << " ";
                        addSymbol(idNode->token.text, vType, idNode->token.line);
                    }
                }
                if (typeNode->isToken) outFile << typeNode->token.text << std::endl;
                else outFile << std::endl;
            }
        }
    }

    if (opNode) {
        for (int i = 0; i < opNode->childCount; ++i) {
            TreeNode* op = opNode->children[i];
            if (op->childCount == 0) continue;
            if (op->isToken && op->token.type == MY_TOKEN_CALL) {
                outFile << "PSTX:" << op->children[0]->token.text << " ";
                if (op->childCount > 1) {
                    TreeNode* vl = op->children[1];
                    for (int j = 0; j < vl->childCount; ++j) {
                        TreeNode* arg = vl->children[j];
                        if (arg->isToken) {
                            outFile << arg->token.text << " ";
                            findSymbol(arg->token.text, arg->token.line);
                        }
                    }
                }
                outFile << "CALL" << std::endl;
                continue;
            }
            TreeNode* leftId = op->children[0];
            if (!leftId->isToken) continue;
            VarType leftType = findSymbol(leftId->token.text, leftId->token.line);
            if (op->childCount >= 2) {
                outFile << "PSTX: " << leftId->token.text << " ";
                VarType rightType = checkExpr(op->children[1]);
                outFile << "= " << std::endl;
                if (leftType != TYPE_UNKNOWN && rightType != TYPE_UNKNOWN && leftType != rightType) {
                    reportError(leftId->token.line, "Type mismatch in assignment");
                }
            }
        }
    }

    if (endNode && endNode->childCount > 0 && endNode->children[0]->isToken) {
        outFile << "PSTX: END " << endNode->children[0]->token.text << std::endl;
    }

    outFile << " TOTAL SEMANTIC ERRORS: " << errorCount << std::endl;
}