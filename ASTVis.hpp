#pragma once
#include <iostream>
#include <stack>
#include <string>
#ifndef ASTVIS_HPP
#define ASTVIS_HPP

// Forward declarations
class TypeConst;
class FuncType;
class MapType;
class TupleType;
class SetType;
class Expr;
class TypeExpr;
class Var;
class PrimeVar;  // NEW: Forward declaration for PrimeVar
class FuncCall;
class Num;
class String;
class Set;
class Map;
class Tuple;
class Decl;
class FuncDecl;
class APIcall;
class Response;
class API;
class Init;
class Spec;
class Stmt;
class Assign;
class FuncCallStmt;
class Program;
class BinaryOp;
class UnaryOp;
class QuantifiedExpr;
class FieldAccess;
class ObjectConstructor;

class ASTVisitor {
public:
    virtual ~ASTVisitor() = default;
    
    // Type Expression visitors
    virtual void visit(const TypeConst &node) = 0;
    virtual void visit(const FuncType &node) = 0;
    virtual void visit(const MapType &node) = 0;
    virtual void visit(const TupleType &node) = 0;
    virtual void visit(const SetType &node) = 0;
    
    // Expression visitors
    virtual void visit(const Var &node) = 0;
    virtual void visit(const PrimeVar &node) = 0;  // NEW: PrimeVar visitor
    virtual void visit(const FuncCall &node) = 0;
    virtual void visit(const Num &node) = 0;
    virtual void visit(const String &node) = 0;
    virtual void visit(const Set &node) = 0;
    virtual void visit(const Map &node) = 0;
    virtual void visit(const Tuple &node) = 0;
    
    // Complex expression visitors
    virtual void visit(const BinaryOp &node) = 0;
    virtual void visit(const UnaryOp &node) = 0;
    virtual void visit(const QuantifiedExpr &node) = 0;
    virtual void visit(const FieldAccess &node) = 0;
    virtual void visit(const ObjectConstructor &node) = 0;
    
    // Declaration visitors
    virtual void visit(const Decl &node) = 0;
    virtual void visit(const FuncDecl &node) = 0;
    
    // API and Related visitors
    virtual void visit(const APIcall &node) = 0;
    virtual void visit(const API &node) = 0;
    virtual void visit(const Response &node) = 0;
    
    // Initialization visitor
    virtual void visit(const Init &node) = 0;
    
    // Specification visitor
    virtual void visit(const Spec &node) = 0;
    
    // Statement visitors
    virtual void visit(const Assign &node) = 0;
    virtual void visit(const FuncCallStmt &node) = 0;
    virtual void visit(const Program &node) = 0;
    
    // Non-const overloads (default implementations that call const versions)
    virtual void visit(TypeConst &node) { visit(const_cast<const TypeConst&>(node)); }
    virtual void visit(FuncType &node) { visit(const_cast<const FuncType&>(node)); }
    virtual void visit(MapType &node) { visit(const_cast<const MapType&>(node)); }
    virtual void visit(TupleType &node) { visit(const_cast<const TupleType&>(node)); }
    virtual void visit(SetType &node) { visit(const_cast<const SetType&>(node)); }
    virtual void visit(Var &node) { visit(const_cast<const Var&>(node)); }
    virtual void visit(PrimeVar &node) { visit(const_cast<const PrimeVar&>(node)); }  // NEW: Non-const PrimeVar
    virtual void visit(FuncCall &node) { visit(const_cast<const FuncCall&>(node)); }
    virtual void visit(Num &node) { visit(const_cast<const Num&>(node)); }
    virtual void visit(String &node) { visit(const_cast<const String&>(node)); }
    virtual void visit(Set &node) { visit(const_cast<const Set&>(node)); }
    virtual void visit(Map &node) { visit(const_cast<const Map&>(node)); }
    virtual void visit(Tuple &node) { visit(const_cast<const Tuple&>(node)); }
    virtual void visit(BinaryOp &node) { visit(const_cast<const BinaryOp&>(node)); }
    virtual void visit(UnaryOp &node) { visit(const_cast<const UnaryOp&>(node)); }
    virtual void visit(QuantifiedExpr &node) { visit(const_cast<const QuantifiedExpr&>(node)); }
    virtual void visit(FieldAccess &node) { visit(const_cast<const FieldAccess&>(node)); }
    virtual void visit(ObjectConstructor &node) { visit(const_cast<const ObjectConstructor&>(node)); }
    virtual void visit(Decl &node) { visit(const_cast<const Decl&>(node)); }
    virtual void visit(FuncDecl &node) { visit(const_cast<const FuncDecl&>(node)); }
    virtual void visit(APIcall &node) { visit(const_cast<const APIcall&>(node)); }
    virtual void visit(API &node) { visit(const_cast<const API&>(node)); }
    virtual void visit(Response &node) { visit(const_cast<const Response&>(node)); }
    virtual void visit(Init &node) { visit(const_cast<const Init&>(node)); }
    virtual void visit(Spec &node) { visit(const_cast<const Spec&>(node)); }
    virtual void visit(Assign &node) { visit(const_cast<const Assign&>(node)); }
    virtual void visit(FuncCallStmt &node) { visit(const_cast<const FuncCallStmt&>(node)); }
    virtual void visit(Program &node) { visit(const_cast<const Program&>(node)); }
};

class PrintVisitor : public ASTVisitor {
public:
    void visit(const TypeConst& node) override;
    void visit(const FuncType& node) override;
    void visit(const MapType& node) override;
    void visit(const TupleType& node) override;
    void visit(const SetType& node) override;
    void visit(const Decl& node) override;
    void visit(const Var& node) override;
    void visit(const PrimeVar& node) override;  // NEW: PrimeVar implementation
    void visit(const FuncCall& node) override;
    void visit(const Num& node) override;
    void visit(const String& node) override;
    void visit(const Set& node) override;
    void visit(const Map& node) override;
    void visit(const Tuple& node) override;
    void visit(const BinaryOp& node) override;
    void visit(const UnaryOp& node) override;
    void visit(const QuantifiedExpr& node) override;
    void visit(const FieldAccess& node) override;
    void visit(const ObjectConstructor& node) override;
    void visit(const FuncDecl& node) override;
    void visit(const Init& node) override;
    void visit(const Response& node) override;
    void visit(const APIcall& node) override;
    void visit(const API& node) override;
    void visit(const Spec& node) override;
    void visit(const Assign& node) override;
    void visit(const FuncCallStmt& node) override;
    void visit(const Program& node) override;
};

class ExpoSEVisitor {
public:
    std::stack<std::string> strings;
    
    virtual ~ExpoSEVisitor() = default;
    
    static std::string pop(std::stack<std::string> &s) {
        if (s.empty()) return "";
        std::string result = s.top();
        s.pop();
        return result;
    }
    
    std::string retrieve() {
        return pop(strings);
    }
    
    virtual void visitExpr(Expr& expr);
    virtual void visitVar(Var& var);
    virtual void visitPrimeVar(PrimeVar& primeVar);  // NEW: PrimeVar visitor for JS generation
    virtual void visitNum(Num& num);
    virtual void visitString(String& str);
    virtual void visitFuncCall(FuncCall& call);
    virtual void visitSet(Set& set);
    virtual void visitMap(Map& map);
    virtual void visitTuple(Tuple& tuple);
    virtual void visitBinaryOp(BinaryOp& binaryOp);
    virtual void visitUnaryOp(UnaryOp& unaryOp);
    virtual void visitQuantifiedExpr(QuantifiedExpr& quantifiedExpr);
    virtual void visitFieldAccess(FieldAccess& fieldAccess);
    virtual void visitObjectConstructor(ObjectConstructor& objectConstructor);
    virtual void visitStmt(Stmt& stmt);
    virtual void visitAssign(Assign& assign);
    virtual void visitFuncCallStmt(FuncCallStmt& funcCallStmt);
    virtual void visitProgram(Program& program);
    virtual void visitInit(Init& init);
    virtual void visitDecl(Decl& decl);
};

#endif // ASTVIS_HPP
