#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <utility>
#include <stdexcept>
#include <map>
#include <set>
#include <regex>

#include "jsCodeGen.h"
#include "../ast.hpp"

using namespace std;

CodeGenerator::CodeGenerator(ExpoSEVisitor *v) : visitor(v) {}

string CodeGenerator::indent(string line, string istring, int level) {
    string indentation = "";
    for(int i = 0; i < level; i++) {
        indentation += istring;
    }
    line = indentation + line;
    return line;
}

string ExpoSEVisitor::retrieve() {
    if(strings.empty()) {
        cout << "strings is empty" << endl; 
        return "";
    }
    std::cout << strings.size() << std::endl;
    return pop(strings);
}

string ExpoSEVisitor::pop(stack<string> &s) {
    if(s.empty()) return "";
    string top = s.top();
    s.pop();
    return top;
}

string CodeGenerator::generateCode(Program& program) {
    visitor->visitProgram(program);

    string raw = visitor->retrieve();
    cout << "This is raw string" << endl;
    cout << raw << endl;
    
    regex del("\n");
    sregex_token_iterator it(raw.begin(), raw.end(), del, -1);
    sregex_token_iterator end;
    vector<string> lines;
    
    while (it != end) {
        lines.push_back(*it);
        ++it;
    }
    
    string indentedCode = "";
    for(int i = lines.size() - 1; i >= 0; i--) {
        indentedCode += lines[i] + '\n';
    }
    
    return indentedCode;
}

// FIXED visitExpr method to handle ALL expression types
void ExpoSEVisitor::visitExpr(Expr& e) {
    switch(e.type) {  // FIXED: was e.expressionType, now e.type
        case VAR:   
            visitVar((Var&)e); 
            break;
        case NUM:   
            visitNum((Num&)e); 
            break;
        case STRING:   
            visitString((String&)e); 
            break;
        case FUNC_CALL:  // FIXED: was FUNCTIONCALL_EXPR, now FUNC_CALL
            visitFuncCall((FuncCall&)e); 
            break;
        case MAP: 
            visitMap((Map&)e); 
            break;
        case SET: 
            visitSet((Set&)e); 
            break;
        case TUPLE: 
            visitTuple((Tuple&)e); 
            break;
        
        // NEW EXPRESSION TYPES from unified AST
        case BINARY_OP: 
            visitBinaryOp((BinaryOp&)e); 
            break;
        case UNARY_OP: 
            visitUnaryOp((UnaryOp&)e); 
            break;
        case QUANTIFIED_EXPR: 
            visitQuantifiedExpr((QuantifiedExpr&)e); 
            break;
        case FIELD_ACCESS: 
            visitFieldAccess((FieldAccess&)e); 
            break;
        case OBJECT_CONSTRUCTOR: 
            visitObjectConstructor((ObjectConstructor&)e); 
            break;
            
        default: 
            throw "ExpoSEVisitor::visitExpr - Unknown expression type.";
    }
}

void ExpoSEVisitor::visitDecl(Decl& d) {
    string name = d.name;
    // For declarations, we don't need type info in JS
    strings.push("let " + name + ";");
}

void ExpoSEVisitor::visitFuncCallStmt(FuncCallStmt& f) {
    // FIXED: Remove accept() call, use direct visitor method
    visitFuncCall(*(f.call));
    string fcall = pop(strings);
    strings.push(fcall + ";");
}

void ExpoSEVisitor::visitFuncCall(FuncCall& f) {
    vector<string> arguments;
    string name = f.name;
    cout << f.name << endl;
    
    // FIXED: Process all arguments using visitExpr instead of accept()
    for(auto& arg : f.args) {
        visitExpr(*arg);
    }
    
    string args = "";
    for(auto& arg : f.args) {
        string argstr = pop(strings);
        arguments.push_back(argstr);
        args += argstr + ",";
    }
    
    if(args.size()) args.pop_back();

    // Handle special function names
    if(f.name == "assume") {
        name = "S$.assume";
    }
    else if(f.name == "assert") {
        name = "S$.assert";
    }
    else if(f.name == "=") {
        string equalCheck = arguments[0] + " == " + arguments[1];
        strings.push(equalCheck);
        return;
    }
    else if(f.name == "not in") {
        string notIn = "!(" + arguments[1] + ".has(" + arguments[0] + "))";
        strings.push(notIn);
        return;
    }
    else if(f.name == "[]") {
        string access = arguments[0] + "[" + arguments[1] + "]";
        strings.push(access);
        return;
    }
    else if(f.name == "dom") {
        strings.push(arguments[0]);
        return;
    }
    else if(f.name == "input") {
        string assign = "var " + args + " = ";
        name = "S$.symbol";
        args += ",";
        args += "\"\"";
        strings.push(assign + name + "(" + args + ")");
        return;
    }
    else if(f.name == "'") {
        // Handle primed variables - just return the argument
        if (!arguments.empty()) {
            strings.push(arguments[0]);
            return;
        }
    }

    strings.push(name + "(" + args + ")");
}

CodeGenerator::~CodeGenerator() {
    delete visitor;
}

void ExpoSEVisitor::visitStmt(Stmt& s) {
    switch (s.type) {  // FIXED: was s.statementType, now s.type
        case ASSIGN:  // FIXED: was StatementType::ASSIGN, now ASSIGN
            visitAssign((Assign&)s);
            break;
        case FUNC_CALL_STMT:  // FIXED: was StatementType::FUNCTIONCALL_STMT, now FUNC_CALL_STMT
            visitFuncCallStmt((FuncCallStmt&)s);
            break;
        default:
            break;  
    }
}

void ExpoSEVisitor::visitAssign(Assign& a) {
    // FIXED: Remove accept() calls, use direct visitor methods
    visitVar(*(a.left));
    string v1 = pop(strings);
    visitExpr(*(a.right));
    string exp1 = pop(strings);
    strings.push("var " + v1 + " = " + exp1 + ";");
}

ExpoSEVisitor::~ExpoSEVisitor() {}

void ExpoSEVisitor::visitVar(Var& v) {
    strings.push(v.name);
}

void ExpoSEVisitor::visitNum(Num& n) {
    strings.push(to_string(n.value));
}

void ExpoSEVisitor::visitString(String &s) {
    strings.push("\"" + s.value + "\"");
}

void ExpoSEVisitor::visitProgram(Program& program) {
    int cnt = 0;
    for(auto& stmt : program.stmts) {  // FIXED: was program.statements, now program.stmts
        cout << cnt++ << endl;
        visitStmt(*stmt);  // FIXED: Remove accept() call, use direct visitor method
    }
    
    string resultantProgram;
    while(!strings.empty()) {
        resultantProgram += pop(strings);
        resultantProgram += "\n";
    }
    strings.push(resultantProgram);
}

void ExpoSEVisitor::visitMap(Map& m) {
    // Handle map entries
    string mapConstruction = "new Map([";
    vector<string> entries;
    
    for(auto& entry : m.pairs) {  // FIXED: was m.value, now m.pairs
        visitVar(*(entry.first));  // FIXED: Remove accept() call
        string key = pop(strings);
        
        visitExpr(*(entry.second));  // FIXED: Remove accept() call
        string value = pop(strings);
        
        entries.push_back("[" + key + ", " + value + "]");
    }
    
    for(size_t i = 0; i < entries.size(); i++) {
        if(i > 0) mapConstruction += ", ";
        mapConstruction += entries[i];
    }
    
    mapConstruction += "])";
    strings.push(mapConstruction);
}

void ExpoSEVisitor::visitSet(Set& s) {
    string setConstruction = "new Set([";
    vector<string> elements;
    
    for(auto& elem : s.elements) {
        visitExpr(*elem);  // FIXED: Remove accept() call
        elements.push_back(pop(strings));
    }
    
    for(size_t i = 0; i < elements.size(); i++) {
        if(i > 0) setConstruction += ", ";
        setConstruction += elements[i];
    }
    
    setConstruction += "])";
    strings.push(setConstruction);
}

void ExpoSEVisitor::visitTuple(Tuple& t) {
    string tupleConstruction = "[";
    vector<string> elements;
    
    for(auto& elem : t.elements) {
        visitExpr(*elem);  // FIXED: Remove accept() call
        elements.push_back(pop(strings));
    }
    
    for(size_t i = 0; i < elements.size(); i++) {
        if(i > 0) tupleConstruction += ", ";
        tupleConstruction += elements[i];
    }
    
    tupleConstruction += "]";
    strings.push(tupleConstruction);
}

void ExpoSEVisitor::visitInit(Init &i) {
    cout << "init\n";
    visitExpr(*(i.expr));  // FIXED: Remove accept() call
    string expression = pop(strings);
    strings.push("var " + i.var->name + " = " + expression + ";");  // FIXED: was i.varName, now i.var->name
}

// NEW VISITOR METHODS for enhanced expressions

void ExpoSEVisitor::visitBinaryOp(BinaryOp& binOp) {
    visitExpr(*(binOp.left));  // FIXED: Remove accept() call
    string left = pop(strings);
    
    visitExpr(*(binOp.right));  // FIXED: Remove accept() call
    string right = pop(strings);
    
    string result;
    switch(binOp.opType) {
        case BinaryOpType::AND:
            result = "(" + left + " && " + right + ")";
            break;
        case BinaryOpType::OR:
            result = "(" + left + " || " + right + ")";
            break;
        case BinaryOpType::EQUALS:
            result = "(" + left + " === " + right + ")";
            break;
        case BinaryOpType::NOT_EQUALS:
            result = "(" + left + " !== " + right + ")";
            break;
        case BinaryOpType::IN:
            // Membership test - assume right operand is a Set or Array
            result = right + ".has(" + left + ")";
            break;
        case BinaryOpType::UNION:
            // Set union
            result = "new Set([..." + left + ", ..." + right + "])";
            break;
        case BinaryOpType::MINUS:
            // Set difference
            result = "new Set([..." + left + "].filter(x => !" + right + ".has(x)))";
            break;
        case BinaryOpType::INTERSECTION:
            // Set intersection
            result = "new Set([..." + left + "].filter(x => " + right + ".has(x)))";
            break;
        default:
            result = "(" + left + " op " + right + ")";
            break;
    }
    
    strings.push(result);
}

void ExpoSEVisitor::visitUnaryOp(UnaryOp& unaryOp) {
    visitExpr(*(unaryOp.operand));  // FIXED: Remove accept() call
    string operand = pop(strings);
    
    string result;
    switch(unaryOp.opType) {
        case UnaryOpType::NOT:
            result = "!" + operand;
            break;
        case UnaryOpType::CARDINALITY:
            // Convert to: operand.size > 0 (assuming operand is collection)
            result = "(" + operand + ".size > 0)";
            break;
        default:
            result = "op(" + operand + ")";
            break;
    }
    
    strings.push(result);
}

void ExpoSEVisitor::visitQuantifiedExpr(QuantifiedExpr& quantifiedExpr) {
    visitExpr(*(quantifiedExpr.collection));  // FIXED: Remove accept() call
    string collection = pop(strings);
    
    visitExpr(*(quantifiedExpr.condition));  // FIXED: Remove accept() call
    string condition = pop(strings);
    
    string result;
    switch(quantifiedExpr.quantifier) {
        case QuantifierType::EXISTS:  // FIXED: was UnaryOpType::EXISTS, now QuantifierType::EXISTS
            // exists var in collection s.t. condition
            // Convert to: collection.some(var => condition)
            result = collection + ".some(" + quantifiedExpr.variable + " => " + condition + ")";
            break;
        case QuantifierType::FORALL:  // FIXED: was UnaryOpType::NOT_EXISTS, now QuantifierType::FORALL
            // forall var in collection s.t. condition  
            // Convert to: collection.every(var => condition)
            result = collection + ".every(" + quantifiedExpr.variable + " => " + condition + ")";
            break;
        default:
            result = "/* quantified expression: " + quantifiedExpr.variable + " */";
            break;
    }
    
    strings.push(result);
}

void ExpoSEVisitor::visitFieldAccess(FieldAccess& fieldAccess) {
    visitExpr(*(fieldAccess.object));  // FIXED: Remove accept() call
    string object = pop(strings);
    
    // Simple field access
    string result = object + "." + fieldAccess.fieldName;
    strings.push(result);
}

void ExpoSEVisitor::visitObjectConstructor(ObjectConstructor& objectConstructor) {
    vector<string> fieldStrings;
    
    for(auto& field : objectConstructor.fields) {
        visitExpr(*(field.second));  // FIXED: Remove accept() call and access second element
        fieldStrings.push_back(field.first + ": " + pop(strings));
    }
    
    // Create object literal syntax
    string result = "{ /* " + objectConstructor.typeName + " */ ";
    for(size_t i = 0; i < fieldStrings.size(); i++) {
        if(i > 0) result += ", ";
        result += fieldStrings[i];
    }
    result += " }";
    
    strings.push(result);
}
