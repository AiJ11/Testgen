#ifndef AST_HPP
#define AST_HPP

#include <iostream>
#include <vector>
#include <memory>
#include <map>
#include <string>
#include <utility>

// Forward declarations - just declare, don't define yet
class ASTVisitor;
class ExpoSEVisitor;

// HTTP Response Codes
enum class HTTPResponseCode {
    OK_200 = 200,
    CREATED_201 = 201,
    BAD_REQUEST_400 = 400,
    UNAUTHORIZED_401 = 401,
    FORBIDDEN_403 = 403,
    NOT_FOUND_404 = 404,
    INTERNAL_SERVER_ERROR_500 = 500
};

// Expression Types - ADDED PRIME_VAR for dashed variables
enum ExprType {
    VAR, FUNC_CALL, NUM, STRING, SET, MAP, TUPLE,
    BINARY_OP, UNARY_OP, QUANTIFIED_EXPR, FIELD_ACCESS, OBJECT_CONSTRUCTOR,
    PRIME_VAR  // NEW: for explicit dashed/prime variables like S'
};

// Binary Operation Types
enum class BinaryOpType {
    AND, OR, EQUALS, NOT_EQUALS, LESS_THAN, GREATER_THAN, 
    LESS_EQUAL, GREATER_EQUAL, PLUS, MINUS, MULTIPLY, DIVIDE,
    IN, NOT_IN, UNION, INTERSECTION, SUBSET
};

// Unary Operation Types  
enum class UnaryOpType {
    NOT, MINUS, CARDINALITY
};

// Quantifier Types
enum class QuantifierType {
    EXISTS, FORALL
};

// Statement Types
enum StmtType {
    ASSIGN, FUNC_CALL_STMT
};

// Base AST Node
class ASTNode {
public:
    virtual ~ASTNode() = default;
    // Remove all visitor calls from header - will be implemented separately
};

// Forward Declarations
class TypeExpr;
class Expr;
class Stmt;
class Decl;

// Type Expressions
class TypeExpr : public ASTNode {
public:
    virtual ~TypeExpr() = default;
    virtual std::unique_ptr<TypeExpr> clone() const = 0;
};

class TypeConst : public TypeExpr {
public:
    std::string type;
    
    TypeConst(const std::string& t) : type(t) {}
    
    std::unique_ptr<TypeExpr> clone() const override {
        return std::make_unique<TypeConst>(type);
    }
};

class FuncType : public TypeExpr {
public:
    std::vector<std::unique_ptr<TypeExpr>> paramTypes;
    std::unique_ptr<TypeExpr> returnType;
    
    FuncType(std::vector<std::unique_ptr<TypeExpr>> params, std::unique_ptr<TypeExpr> ret)
        : paramTypes(std::move(params)), returnType(std::move(ret)) {}
    
    std::unique_ptr<TypeExpr> clone() const override {
        std::vector<std::unique_ptr<TypeExpr>> clonedParams;
        for (const auto& param : paramTypes) {
            clonedParams.push_back(param->clone());
        }
        return std::make_unique<FuncType>(std::move(clonedParams), returnType->clone());
    }
};

class MapType : public TypeExpr {
public:
    std::unique_ptr<TypeExpr> domain;
    std::unique_ptr<TypeExpr> range;
    
    MapType(std::unique_ptr<TypeExpr> d, std::unique_ptr<TypeExpr> r)
        : domain(std::move(d)), range(std::move(r)) {}
    
    std::unique_ptr<TypeExpr> clone() const override {
        return std::make_unique<MapType>(domain->clone(), range->clone());
    }
};

class TupleType : public TypeExpr {
public:
    std::vector<std::unique_ptr<TypeExpr>> types;
    
    TupleType(std::vector<std::unique_ptr<TypeExpr>> t) : types(std::move(t)) {}
    
    std::unique_ptr<TypeExpr> clone() const override {
        std::vector<std::unique_ptr<TypeExpr>> clonedTypes;
        for (const auto& type : types) {
            clonedTypes.push_back(type->clone());
        }
        return std::make_unique<TupleType>(std::move(clonedTypes));
    }
};

class SetType : public TypeExpr {
public:
    std::unique_ptr<TypeExpr> elementType;
    
    SetType(std::unique_ptr<TypeExpr> elem) : elementType(std::move(elem)) {}
    
    std::unique_ptr<TypeExpr> clone() const override {
        return std::make_unique<SetType>(elementType->clone());
    }
};

// Base Expression Class
class Expr : public ASTNode {
public:
    ExprType type;
    
    Expr(ExprType t) : type(t) {}
    virtual ~Expr() = default;
    virtual std::unique_ptr<Expr> clone() const = 0;
};

// Variable Expression
class Var : public Expr {
public:
    std::string name;
    
    Var(const std::string& n) : Expr(VAR), name(n) {}
    
    std::unique_ptr<Expr> clone() const override {
        return std::make_unique<Var>(name);
    }
};

// NEW: Prime Variable Expression for explicit dashed variables like S'
class PrimeVar : public Expr {
public:
    std::string base; // e.g., "S" for S'
    
    explicit PrimeVar(std::string base) : Expr(PRIME_VAR), base(std::move(base)) {}
    
    void accept(ASTVisitor &v) const { /* to be implemented */ }
    void accept(ASTVisitor &v) { /* to be implemented */ }
    void accept(ExpoSEVisitor *v) { /* to be implemented */ }
    
    std::unique_ptr<Expr> clone() const override { 
        return std::make_unique<PrimeVar>(base); 
    }
};

// Function Call Expression
class FuncCall : public Expr {
public:
    std::string name;
    std::vector<std::unique_ptr<Expr>> args;
    
    FuncCall(const std::string& n, std::vector<std::unique_ptr<Expr>> a)
        : Expr(FUNC_CALL), name(n), args(std::move(a)) {}
    
    std::unique_ptr<Expr> clone() const override {
        std::vector<std::unique_ptr<Expr>> clonedArgs;
        for (const auto& arg : args) {
            clonedArgs.push_back(arg->clone());
        }
        return std::make_unique<FuncCall>(name, std::move(clonedArgs));
    }
};

// Number Expression
class Num : public Expr {
public:
    double value;
    
    Num(double v) : Expr(NUM), value(v) {}
    
    std::unique_ptr<Expr> clone() const override {
        return std::make_unique<Num>(value);
    }
};

// String Expression
class String : public Expr {
public:
    std::string value;
    
    String(const std::string& v) : Expr(STRING), value(v) {}
    
    std::unique_ptr<Expr> clone() const override {
        return std::make_unique<String>(value);
    }
};

// Set Expression
class Set : public Expr {
public:
    std::vector<std::unique_ptr<Expr>> elements;
    
    Set(std::vector<std::unique_ptr<Expr>> elems) : Expr(SET), elements(std::move(elems)) {}
    
    std::unique_ptr<Expr> clone() const override {
        std::vector<std::unique_ptr<Expr>> clonedElements;
        for (const auto& elem : elements) {
            clonedElements.push_back(elem->clone());
        }
        return std::make_unique<Set>(std::move(clonedElements));
    }
};

// Map Expression
class Map : public Expr {
public:
    std::vector<std::pair<std::unique_ptr<Var>, std::unique_ptr<Expr>>> pairs;
    
    Map(std::vector<std::pair<std::unique_ptr<Var>, std::unique_ptr<Expr>>> p)
        : Expr(MAP), pairs(std::move(p)) {}
    
    std::unique_ptr<Expr> clone() const override {
        std::vector<std::pair<std::unique_ptr<Var>, std::unique_ptr<Expr>>> clonedPairs;
        for (const auto& pair : pairs) {
            clonedPairs.emplace_back(
                std::unique_ptr<Var>(static_cast<Var*>(pair.first->clone().release())),
                pair.second->clone()
            );
        }
        return std::make_unique<Map>(std::move(clonedPairs));
    }
};

// Tuple Expression  
class Tuple : public Expr {
public:
    std::vector<std::unique_ptr<Expr>> elements;  // Fixed: changed from 'expr' to 'elements'
    
    Tuple(std::vector<std::unique_ptr<Expr>> elems) : Expr(TUPLE), elements(std::move(elems)) {}
    
    std::unique_ptr<Expr> clone() const override {
        std::vector<std::unique_ptr<Expr>> clonedElements;
        for (const auto& elem : elements) {
            clonedElements.push_back(elem->clone());
        }
        return std::make_unique<Tuple>(std::move(clonedElements));
    }
};

// Binary Operation Expression
class BinaryOp : public Expr {
public:
    BinaryOpType opType;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
    
    BinaryOp(BinaryOpType op, std::unique_ptr<Expr> left, std::unique_ptr<Expr> right)
        : Expr(BINARY_OP), opType(op), left(std::move(left)), right(std::move(right)) {}
    
    std::unique_ptr<Expr> clone() const override {
        return std::make_unique<BinaryOp>(opType, left->clone(), right->clone());
    }
};

// Unary Operation Expression
class UnaryOp : public Expr {
public:
    UnaryOpType opType;
    std::unique_ptr<Expr> operand;
    
    UnaryOp(UnaryOpType op, std::unique_ptr<Expr> operand)
        : Expr(UNARY_OP), opType(op), operand(std::move(operand)) {}
    
    std::unique_ptr<Expr> clone() const override {
        return std::make_unique<UnaryOp>(opType, operand->clone());
    }
};

// Quantified Expression
class QuantifiedExpr : public Expr {
public:
    QuantifierType quantifier;
    std::string variable;
    std::unique_ptr<Expr> collection;
    std::unique_ptr<Expr> condition;
    
    QuantifiedExpr(QuantifierType quantifier, std::string var, 
                   std::unique_ptr<Expr> collection, std::unique_ptr<Expr> condition)
        : Expr(QUANTIFIED_EXPR), quantifier(quantifier), variable(std::move(var)), 
          collection(std::move(collection)), condition(std::move(condition)) {}
    
    std::unique_ptr<Expr> clone() const override {
        return std::make_unique<QuantifiedExpr>(quantifier, variable, 
                                               collection->clone(), condition->clone());
    }
};

// Field Access Expression
class FieldAccess : public Expr {
public:
    std::unique_ptr<Expr> object;
    std::string fieldName;
    
    FieldAccess(std::unique_ptr<Expr> object, std::string field)
        : Expr(FIELD_ACCESS), object(std::move(object)), fieldName(std::move(field)) {}
    
    std::unique_ptr<Expr> clone() const override {
        return std::make_unique<FieldAccess>(object->clone(), fieldName);
    }
};

// Object Constructor Expression
class ObjectConstructor : public Expr {
public:
    std::string typeName;
    std::vector<std::pair<std::string, std::unique_ptr<Expr>>> fields;
    
    ObjectConstructor(std::string typeName, std::vector<std::pair<std::string, std::unique_ptr<Expr>>> fields)
        : Expr(OBJECT_CONSTRUCTOR), typeName(std::move(typeName)), fields(std::move(fields)) {}
    
    std::unique_ptr<Expr> clone() const override {
        std::vector<std::pair<std::string, std::unique_ptr<Expr>>> clonedFields;
        for (const auto& field : fields) {
            clonedFields.emplace_back(field.first, field.second->clone());
        }
        return std::make_unique<ObjectConstructor>(typeName, std::move(clonedFields));
    }
};

// Declaration
class Decl : public ASTNode {
public:
    std::string name;
    std::unique_ptr<TypeExpr> type;
    
    Decl(const std::string& n, std::unique_ptr<TypeExpr> t) : name(n), type(std::move(t)) {}
    
    std::unique_ptr<Decl> clone() const {
        return std::make_unique<Decl>(name, type->clone());
    }
};

// Function Declaration
class FuncDecl : public ASTNode {
public:
    std::string name;
    std::vector<std::unique_ptr<TypeExpr>> paramTypes;
    std::pair<HTTPResponseCode, std::unique_ptr<TypeExpr>> returnType;
    
    FuncDecl(const std::string& n, std::vector<std::unique_ptr<TypeExpr>> params,
             std::pair<HTTPResponseCode, std::unique_ptr<TypeExpr>> ret)
        : name(n), paramTypes(std::move(params)), returnType(std::move(ret)) {}
    
    std::unique_ptr<FuncDecl> clone() const {
        std::vector<std::unique_ptr<TypeExpr>> clonedParams;
        for (const auto& param : paramTypes) {
            clonedParams.push_back(param->clone());
        }
        auto clonedReturn = std::make_pair(
            returnType.first,
            returnType.second ? returnType.second->clone() : nullptr
        );
        return std::make_unique<FuncDecl>(name, std::move(clonedParams), std::move(clonedReturn));
    }
};

// Response
class Response {
public:
    HTTPResponseCode code;
    std::unique_ptr<Expr> expr;
    
    Response(HTTPResponseCode c, std::unique_ptr<Expr> e) : code(c), expr(std::move(e)) {}
    
    std::unique_ptr<Response> clone() const {
        return std::make_unique<Response>(code, expr ? expr->clone() : nullptr);
    }
};

// API Call
class APIcall : public ASTNode {
public:
    std::unique_ptr<FuncCall> call;
    Response response;
    
    APIcall(std::unique_ptr<FuncCall> c, Response r) : call(std::move(c)), response(std::move(r)) {}
    
    std::unique_ptr<APIcall> clone() const {
        return std::make_unique<APIcall>(
            std::unique_ptr<FuncCall>(static_cast<FuncCall*>(call->clone().release())), 
            std::move(*response.clone())
        );
    }
};

// API
class API : public ASTNode {
public:
    std::unique_ptr<Expr> pre;
    std::unique_ptr<APIcall> call;
    Response post;
    
    API(std::unique_ptr<Expr> precondition, std::unique_ptr<APIcall> apiCall, Response postcondition)
        : pre(std::move(precondition)), call(std::move(apiCall)), post(std::move(postcondition)) {}
    
    std::unique_ptr<API> clone() const {
        return std::make_unique<API>(
            pre->clone(),
            std::unique_ptr<APIcall>(static_cast<APIcall*>(call->clone().release())),
            std::move(*post.clone())
        );
    }
};

// Base Statement Class
class Stmt : public ASTNode {
public:
    StmtType type;
    
    Stmt(StmtType t) : type(t) {}
    virtual ~Stmt() = default;
    virtual std::unique_ptr<Stmt> clone() const = 0;
};

// Assignment Statement
class Assign : public Stmt {
public:
    std::unique_ptr<Var> left;
    std::unique_ptr<Expr> right;
    
    Assign(std::unique_ptr<Var> l, std::unique_ptr<Expr> r)
        : Stmt(ASSIGN), left(std::move(l)), right(std::move(r)) {}
    
    std::unique_ptr<Stmt> clone() const override {
        return std::make_unique<Assign>(
            std::unique_ptr<Var>(static_cast<Var*>(left->clone().release())),
            right->clone()
        );
    }
};

// Function Call Statement
class FuncCallStmt : public Stmt {
public:
    std::unique_ptr<FuncCall> call;
    
    FuncCallStmt(std::unique_ptr<FuncCall> c) : Stmt(FUNC_CALL_STMT), call(std::move(c)) {}
    
    std::unique_ptr<Stmt> clone() const override {
        return std::make_unique<FuncCallStmt>(
            std::unique_ptr<FuncCall>(static_cast<FuncCall*>(call->clone().release()))
        );
    }
};

// Initialization
class Init : public ASTNode {
public:
    std::unique_ptr<Var> var;
    std::unique_ptr<Expr> expr;
    
    Init(std::unique_ptr<Var> v, std::unique_ptr<Expr> e) : var(std::move(v)), expr(std::move(e)) {}
    
    std::unique_ptr<Init> clone() const {
        return std::make_unique<Init>(
            std::unique_ptr<Var>(static_cast<Var*>(var->clone().release())),
            expr->clone()
        );
    }
};

// Specification - ENHANCED with convenience aliases
class Spec : public ASTNode {
public:
    std::vector<std::unique_ptr<Decl>> globals;
    std::vector<std::unique_ptr<Init>> init;  // Changed from 'inits' to 'init' to match your existing usage
    std::vector<std::unique_ptr<FuncDecl>> functions;
    std::vector<std::unique_ptr<API>> apis;
    
    Spec(std::vector<std::unique_ptr<Decl>> g, std::vector<std::unique_ptr<Init>> i,
         std::vector<std::unique_ptr<FuncDecl>> f, std::vector<std::unique_ptr<API>> a)
        : globals(std::move(g)), init(std::move(i)), functions(std::move(f)), apis(std::move(a)) {}
    
    // Convenience aliases for backward compatibility
    const std::vector<std::unique_ptr<API>>& blocks() const { return apis; }
    std::vector<std::unique_ptr<API>>& blocks() { return apis; }
    
    const std::vector<std::unique_ptr<Init>>& inits() const { return init; }
    std::vector<std::unique_ptr<Init>>& inits() { return init; }
    
    std::unique_ptr<Spec> clone() const {
        std::vector<std::unique_ptr<Decl>> clonedGlobals;
        for (const auto& global : globals) {
            clonedGlobals.push_back(global->clone());
        }
        
        std::vector<std::unique_ptr<Init>> clonedInits;
        for (const auto& init : this->init) {
            clonedInits.push_back(init->clone());
        }
        
        std::vector<std::unique_ptr<FuncDecl>> clonedFunctions;
        for (const auto& func : functions) {
            clonedFunctions.push_back(func->clone());
        }
        
        std::vector<std::unique_ptr<API>> clonedApis;
        for (const auto& api : apis) {
            clonedApis.push_back(api->clone());
        }
        
        return std::make_unique<Spec>(std::move(clonedGlobals), std::move(clonedInits),
                                      std::move(clonedFunctions), std::move(clonedApis));
    }
};

// Program
class Program : public ASTNode {
public:
    std::vector<std::unique_ptr<Stmt>> stmts;
    
    Program(std::vector<std::unique_ptr<Stmt>> s) : stmts(std::move(s)) {}
    
    std::unique_ptr<Program> clone() const {
        std::vector<std::unique_ptr<Stmt>> clonedStmts;
        for (const auto& stmt : stmts) {
            clonedStmts.push_back(stmt->clone());
        }
        return std::make_unique<Program>(std::move(clonedStmts));
    }
};

#endif // AST_HPP
