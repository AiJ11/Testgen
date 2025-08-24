#ifndef VISITOR_H
#define VISITOR_H

#include <iostream>
#include <string>
#include <stack>
#include <vector>
#include <regex>

using namespace std;

// Forward declarations - now includes NEW expression types
class TypeConst;
class FuncType;
class MapType;
class TupleType;
class SetType;
class Expr;
class TypeExpr;
class Var;
class FuncCall;
class Num;
class Set;
class Map;
class Tuple;
class String;
class PolymorphicFuncCall;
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

// NEW forward declarations from unified AST
class BinaryOp;
class UnaryOp;
class QuantifiedExpr;
class FieldAccess;
class ObjectConstructor;

enum class HTTPResponseCode;

class ExpoSEVisitor {
protected:

public:
    stack<string> strings;
    static string pop(stack<string> &);
    string retrieve();
    
    // EXISTING VISITOR METHODS
    void visitDecl(Decl &);
    void visitExpr(Expr &);
    void visitVar(Var &);
    void visitFuncCall(FuncCall &);
    void visitNum(Num &);
    void visitSet(Set &);
    void visitMap(Map &);
    void visitString(String &);
    void visitTuple(Tuple &);  // ADD: was commented out
    void visitInit(Init &);
    void visitStmt(Stmt&);
    void visitAssign(Assign&);
    void visitFuncCallStmt(FuncCallStmt&);
    void visitProgram(Program&);
    
    // NEW VISITOR METHODS for enhanced expressions
    void visitBinaryOp(BinaryOp &);
    void visitUnaryOp(UnaryOp &);
    void visitQuantifiedExpr(QuantifiedExpr &);
    void visitFieldAccess(FieldAccess &);
    void visitObjectConstructor(ObjectConstructor &);
    
    virtual ~ExpoSEVisitor();
};

#endif
