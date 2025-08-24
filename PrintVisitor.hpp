#pragma once
#include <iostream>
#include <iomanip>
#include "ast.hpp"

class PrintVisitor : public ASTVisitor {
private:
    int indent = 0;

    void printIndent() {
        for (int i = 0; i < indent; i++) {
            std::cout << "  ";
        }
    }

public:
    // EXISTING TYPE EXPRESSION VISITORS
    void visit(const TypeConst &node) override {
        printIndent();
        std::cout << "TypeConst: " << node.name << '\n';
    }

    void visit(const FuncType &node) override {
        printIndent();
        std::cout << "FuncType:\n";
        indent++;

        printIndent();
        std::cout << "Parameters:\n";
        indent++;
        for (const auto &param : node.params) {
            param->accept(*this);
        }
        indent--;

        printIndent();
        std::cout << "Return type:\n";
        indent++;
        if (node.returnType) node.returnType->accept(*this);
        indent--;

        indent--;
    }

    void visit(const MapType &node) override {
        printIndent();
        std::cout << "MapType:\n";
        indent++;

        printIndent();
        std::cout << "Domain:\n";
        if (node.domain) {
            indent++;
            node.domain->accept(*this);
            indent--;
        }

        printIndent();
        std::cout << "Range:\n";
        if (node.range) {
            indent++;
            node.range->accept(*this);
            indent--;
        }

        indent--;
    }

    void visit(const TupleType &node) override {
        printIndent();
        std::cout << "TupleType:\n";
        indent++;
        for (const auto &elem : node.elements) {
            if (elem) elem->accept(*this);
        }
        indent--;
    }

    void visit(const SetType &node) override {
        printIndent();
        std::cout << "SetType:\n";
        if (node.elementType) {
            indent++;
            node.elementType->accept(*this);
            indent--;
        }
    }

    // EXPRESSION VISITORS
    void visit(const Var &node) override {
        printIndent();
        std::cout << "Var: " << node.name << '\n';
    }

    void visit(const FuncCall &node) override {
        printIndent();
        std::cout << "FuncCall: " << node.name << "\n";
        indent++;
        for (const auto &arg : node.args) {
            arg->accept(*this);
        }
        indent--;
    }

    void visit(const Num &node) override {
        printIndent();
        std::cout << "Num: " << node.value << '\n';
    }

    void visit(const String &node) override {
        printIndent();
        std::cout << "String: " << node.value << '\n';
    }

    void visit(const Set &node) override {
        printIndent();
        std::cout << "Set:\n";
        indent++;
        for (const auto &elem : node.elements) {
            elem->accept(*this);
        }
        indent--;
    }

    void visit(const Map &node) override {
        printIndent();
        std::cout << "Map:\n";
        indent++;
        for (const auto &pair : node.value) {
            printIndent();
            std::cout << "Key:\n";
            indent++;
            pair.first->accept(*this);
            indent--;

            printIndent();
            std::cout << "Value:\n";
            indent++;
            pair.second->accept(*this);
            indent--;
        }
        indent--;
    }

    void visit(const Tuple &node) override {
        printIndent();
        std::cout << "Tuple:\n";
        indent++;
        for (const auto &expr : node.elements) {  // FIXED: was node.expr
            expr->accept(*this);
        }
        indent--;
    }

    // NEW VISITOR IMPLEMENTATIONS FOR COMPLEX EXPRESSIONS
    void visit(const BinaryOp& node) override {
        printIndent();
        std::cout << "BinaryOp: ";
        switch(node.opType) {
            case BinaryOpType::AND: std::cout << "AND"; break;
            case BinaryOpType::OR: std::cout << "OR"; break;
            case BinaryOpType::EQUALS: std::cout << "EQUALS"; break;
            case BinaryOpType::NOT_EQUALS: std::cout << "NOT_EQUALS"; break;
            case BinaryOpType::IN: std::cout << "IN"; break;
            case BinaryOpType::ARROW: std::cout << "ARROW"; break;
            case BinaryOpType::UNION: std::cout << "UNION"; break;
            case BinaryOpType::MINUS: std::cout << "MINUS"; break;
            case BinaryOpType::INTERSECTION: std::cout << "INTERSECTION"; break;
        }
        std::cout << "\n";
        
        printIndent();
        std::cout << "Left:\n";
        if (node.left) {
            indent++;
            node.left->accept(*this);
            indent--;
        }
        
        printIndent();
        std::cout << "Right:\n";
        if (node.right) {
            indent++;
            node.right->accept(*this);
            indent--;
        }
    }

    void visit(const UnaryOp& node) override {
        printIndent();
        std::cout << "UnaryOp: ";
        switch(node.opType) {
            case UnaryOpType::NOT: std::cout << "NOT"; break;
            case UnaryOpType::EXISTS: std::cout << "EXISTS"; break;
            case UnaryOpType::NOT_EXISTS: std::cout << "NOT_EXISTS"; break;
        }
        std::cout << "\n";
        
        printIndent();
        std::cout << "Operand:\n";
        if (node.operand) {
            indent++;
            node.operand->accept(*this);
            indent--;
        }
    }

    void visit(const QuantifiedExpr& node) override {
        printIndent();
        std::cout << "QuantifiedExpr: ";
        switch(node.quantifier) {
            case UnaryOpType::EXISTS: std::cout << "EXISTS"; break;
            case UnaryOpType::NOT_EXISTS: std::cout << "NOT_EXISTS"; break;
            default: std::cout << "UNKNOWN"; break;
        }
        std::cout << " " << node.variable << " IN ";
        
        if (node.collection) {
            std::cout << "\n";
            printIndent();
            std::cout << "Collection:\n";
            indent++;
            node.collection->accept(*this);
            indent--;
        }
        
        std::cout << "\n";
        printIndent();
        std::cout << "Condition:\n";
        if (node.condition) {
            indent++;
            node.condition->accept(*this);
            indent--;
        }
    }

    void visit(const FieldAccess& node) override {
        printIndent();
        std::cout << "FieldAccess: ";
        if (node.object) {
            node.object->accept(*this);
        }
        std::cout << "." << node.fieldName << std::endl;
    }

    void visit(const ObjectConstructor& node) override {
        printIndent();
        std::cout << "ObjectConstructor: " << node.typeName << "{\n";
        indent++;
        for (size_t i = 0; i < node.fields.size(); i++) {
            if (i > 0) {
                printIndent();
                std::cout << ",\n";
            }
            node.fields[i]->accept(*this);
        }
        indent--;
        printIndent();
        std::cout << "}" << std::endl;
    }

    // DECLARATION VISITORS
    void visit(const Decl &node) override {
        printIndent();
        std::cout << "Declaration: " << node.name << "\n";
        indent++;
        if (node.type) node.type->accept(*this);
        std::cout << "\n";
        indent--;
    }

    void visit(const FuncDecl &node) override {
        printIndent();
        std::cout << "Function Declaration: " << node.name << "\n";
        indent++;

        printIndent();
        std::cout << "Parameters:\n";
        indent++;
        for (const auto &param : node.params) {
            param->accept(*this);
        }
        indent--;

        printIndent();
        std::cout << "Return Type (HTTP Code: " << static_cast<int>(node.returnType.first) << "):\n";
        indent++;
        for (const auto &type : node.returnType.second) {
            type->accept(*this);
        }
        indent--;

        indent--;
    }

    // API AND RELATED VISITORS
    void visit(const APIcall &node) override {
        printIndent();
        std::cout << "API Call:\n";
        indent++;

        printIndent();
        std::cout << "Function Call:\n";
        indent++;
        node.call->accept(*this);
        indent--;

        printIndent();
        std::cout << "Response (HTTP Code: " << static_cast<int>(node.response.code) << "):\n";
        if (node.response.expr) {
            indent++;
            node.response.expr->accept(*this);
            indent--;
        }
        indent--;
    }

    void visit(const API &node) override {
        printIndent();
        std::cout << "API:\n";
        indent++;

        printIndent();
        std::cout << "Precondition:\n";
        indent++;
        node.pre->accept(*this);
        indent--;

        printIndent();
        std::cout << "Call:\n";
        indent++;
        node.call->accept(*this);
        indent--;

        printIndent();
        std::cout << "Response:\n";
        indent++;
        if (node.response.expr) node.response.expr->accept(*this);
        indent--;

        indent--;
    }

    void visit(const Response &node) override {
        printIndent();
        std::cout << "Response (HTTP Code: " << static_cast<int>(node.code) << "):\n";
        if (node.expr) {
            indent++;
            node.expr->accept(*this);
            indent--;
        }
    }

    // INITIALIZATION VISITOR
    void visit(const Init &node) override {
        printIndent();
        std::cout << "Initialization: " << node.varName << "\n";
        indent++;
        node.expr->accept(*this);
        indent--;
    }

    // SPEC VISITOR
    void visit(const Spec &node) override {
        printIndent();
        std::cout << "Specification:\n";
        indent++;

        printIndent();
        std::cout << "Globals:\n";
        indent++;
        for (const auto &global : node.globals) {
            global->accept(*this);
        }
        indent--;

        printIndent();
        std::cout << "Initializations:\n";
        indent++;
        for (const auto &init : node.init) {
            init->accept(*this);
        }
        indent--;

        printIndent();
        std::cout << "Functions:\n";
        indent++;
        for (const auto &func : node.functions) {
            func->accept(*this);
        }
        indent--;

        printIndent();
        std::cout << "API Blocks:\n";
        indent++;
        for (const auto &block : node.blocks) {
            block->accept(*this);
        }
        indent--;

        indent--;
    }

    // STATEMENT VISITORS
    void visit(const Assign &node) override {
        printIndent();
        std::cout << "Assign: ";
        if (node.left) {
            node.left->accept(*this);
        } else {
            std::cout << "<null_var>";
        }
        std::cout << " = ";

        if (node.right) {
            node.right->accept(*this);
        } else {
            std::cout << "<null_expr>";
        }
        std::cout << "\n";
    }

    void visit(const FuncCallStmt &node) override {
        printIndent();
        std::cout << "FuncCallStmt: ";
        if (node.call) node.call->accept(*this);
        std::cout << "\n";
    }

    void visit(const Program &node) override {
        printIndent();
        std::cout << "Program:\n";
        indent++;
        for (const auto &stmt : node.statements) {
            stmt->accept(*this);
        }
        indent--;
    }
};
