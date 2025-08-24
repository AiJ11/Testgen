#ifndef ALGO_HPP
#define ALGO_HPP

#include <vector>
#include <memory>
#include <string>
#include <iostream>
#include <map>
#include <set>
#include "ast.hpp"
#include "symbol_table.hpp"

// GAMMA (Γ) TABLE - Explicit formal→actual parameter mapping
class GammaTable {
private:
    std::map<std::string, std::string> formalToActual;
    
public:
    void setMapping(const std::string& formal, const std::string& actual) {
        formalToActual[formal] = actual;
        std::cout << "    Γ[" << formal << " ↦ " << actual << "]" << std::endl;
    }
    
    std::string getMapping(const std::string& formal) const {
        auto it = formalToActual.find(formal);
        return (it != formalToActual.end()) ? it->second : formal;
    }
    
    bool hasMapping(const std::string& formal) const {
        return formalToActual.find(formal) != formalToActual.end();
    }
    
    void printMappings() const {
        std::cout << "  Γ mappings: {";
        for (const auto& pair : formalToActual) {
            std::cout << pair.first << "→" << pair.second << ", ";
        }
        std::cout << "}" << std::endl;
    }
    
    void clear() {
        formalToActual.clear();
    }
};

// TEST STRING (TS) ELEMENT
struct TestStringElement {
    std::string fname;  // Function name to match
    
    TestStringElement(const std::string& name) : fname(name) {}
};

// Forward declarations
std::unique_ptr<Expr> addthedashexpr(const std::unique_ptr<Expr>& exp);
std::unique_ptr<Expr> removethedashexpr(const std::unique_ptr<Expr>& exp);

// SNAPSHOT SEMANTICS HELPERS
// Build a set of global names for quick lookup
static inline std::set<std::string> makeGlobalSet(const std::vector<std::unique_ptr<Decl>>& globals) {
    std::set<std::string> s;
    for (const auto& g : globals) s.insert(g->name);
    return s;
}

// Rewrite post for snapshot semantics:
// - Var(G) where G is global -> Var(G_old)   [pre-state]
// - PrimeVar(G)               -> Var(G)       [post-state]
// - Everything else recurses
static std::unique_ptr<Expr> rewritePostForSnapshots(const std::unique_ptr<Expr>& e,
                                                     const std::set<std::string>& globals) {
    if (!e) return nullptr;
    switch (e->type) {
        case VAR: {
            auto* v = static_cast<Var*>(e.get());
            if (globals.count(v->name)) return std::make_unique<Var>(v->name + "_old");
            return e->clone();
        }
        case PRIME_VAR: {
            auto* p = static_cast<PrimeVar*>(e.get());
            return std::make_unique<Var>(p->base);
        }
        case FUNC_CALL: {
            auto* f = static_cast<FuncCall*>(e.get());
            std::vector<std::unique_ptr<Expr>> args;
            args.reserve(f->args.size());
            for (auto& a : f->args) args.push_back(rewritePostForSnapshots(a, globals));
            return std::make_unique<FuncCall>(f->name, std::move(args));
        }
        case BINARY_OP: {
            auto* b = static_cast<BinaryOp*>(e.get());
            auto L = rewritePostForSnapshots(b->left, globals);
            auto R = rewritePostForSnapshots(b->right, globals);
            return std::make_unique<BinaryOp>(b->opType, std::move(L), std::move(R));
        }
        case UNARY_OP: {
            auto* u = static_cast<UnaryOp*>(e.get());
            auto X = rewritePostForSnapshots(u->operand, globals);
            return std::make_unique<UnaryOp>(u->opType, std::move(X));
        }
        case SET: {
            auto* s = static_cast<Set*>(e.get());
            std::vector<std::unique_ptr<Expr>> es;
            es.reserve(s->elements.size());
            for (auto& el : s->elements) es.push_back(rewritePostForSnapshots(el, globals));
            return std::make_unique<Set>(std::move(es));
        }
        case TUPLE: {
            auto* t = static_cast<Tuple*>(e.get());
            std::vector<std::unique_ptr<Expr>> es;
            es.reserve(t->elements.size());
            for (auto& el : t->elements) es.push_back(rewritePostForSnapshots(el, globals));
            return std::make_unique<Tuple>(std::move(es));
        }
        case MAP: {
            auto* m = static_cast<Map*>(e.get());
            std::vector<std::pair<std::unique_ptr<Var>, std::unique_ptr<Expr>>> ps;
            ps.reserve(m->pairs.size());
            for (auto& pr : m->pairs) {
                auto keyExpr = std::unique_ptr<Expr>(pr.first->clone().release());
                auto newKeyExpr = rewritePostForSnapshots(keyExpr, globals);
                auto newKey = std::unique_ptr<Var>(static_cast<Var*>(newKeyExpr.release()));
                auto newVal = rewritePostForSnapshots(pr.second, globals);
                ps.emplace_back(std::move(newKey), std::move(newVal));
            }
            return std::make_unique<Map>(std::move(ps));
        }
        case FIELD_ACCESS: {
            auto* fa = static_cast<FieldAccess*>(e.get());
            auto obj = rewritePostForSnapshots(fa->object, globals);
            return std::make_unique<FieldAccess>(std::move(obj), fa->fieldName);
        }
        case OBJECT_CONSTRUCTOR: {
            auto* oc = static_cast<ObjectConstructor*>(e.get());
            std::vector<std::pair<std::string, std::unique_ptr<Expr>>> fields;
            fields.reserve(oc->fields.size());
            for (auto& kv : oc->fields) {
                fields.emplace_back(kv.first, rewritePostForSnapshots(kv.second, globals));
            }
            return std::make_unique<ObjectConstructor>(oc->typeName, std::move(fields));
        }
        default:
            return e->clone();
    }
}

// FUNCTION DECLARATION LOOKUP
FuncDecl* findFunctionDeclaration(const std::vector<std::unique_ptr<FuncDecl>>& functions, 
                                 const std::string& functionName) {
    for (const auto& funcDecl : functions) {
        if (funcDecl->name == functionName) {
            return funcDecl.get();
        }
    }
    return nullptr;
}

// EXTRACT FORMAL PARAMETER NAMES FROM FUNCTION DECLARATION
std::vector<std::string> extractFormalParameterNames(FuncDecl* funcDecl) {
    std::vector<std::string> formals;
    
    for (size_t i = 0; i < funcDecl->paramTypes.size(); ++i) {
        if (auto typeConst = dynamic_cast<TypeConst*>(funcDecl->paramTypes[i].get())) {
            if (typeConst->type == "Token" || typeConst->type == "string") {
                if (i == 0) {
                    formals.push_back("t");
                } else if (i == 1) {
                    formals.push_back("data");
                } else {
                    formals.push_back("param" + std::to_string(i));
                }
            } else {
                formals.push_back("param" + std::to_string(i));
            }
        } else {
            formals.push_back("param" + std::to_string(i));
        }
    }
    
    return formals;
}

// GET TYPE STRING FROM TYPE EXPRESSION
std::string getTypeName(TypeExpr* typeExpr) {
    if (auto typeConst = dynamic_cast<TypeConst*>(typeExpr)) {
        return typeConst->type;
    }
    return "unknown";
}

// BUILD GAMMA (Γ) TABLE - Explicit formal→actual mapping from function declaration
GammaTable buildGammaTable(FuncDecl* funcDecl, FuncCall* apiCall, SymbolTable& table) {
    GammaTable gamma;
    
    if (!funcDecl) {
        std::cout << "  Warning: No function declaration found, using positional mapping" << std::endl;
        for (size_t i = 0; i < apiCall->args.size(); ++i) {
            if (apiCall->args[i]->type == VAR) {
                Var* var = static_cast<Var*>(apiCall->args[i].get());
                std::string versionedName = table.ensureVariable(var->name);
                gamma.setMapping("param" + std::to_string(i), versionedName);
            }
        }
        return gamma;
    }
    
    std::cout << "  Building Γ from FuncDecl '" << funcDecl->name << "'" << std::endl;
    
    std::vector<std::string> formals = extractFormalParameterNames(funcDecl);
    
    for (size_t i = 0; i < formals.size() && i < apiCall->args.size(); ++i) {
        if (apiCall->args[i]->type == VAR) {
            Var* actualVar = static_cast<Var*>(apiCall->args[i].get());
            std::string versionedName = table.ensureVariable(actualVar->name);
            gamma.setMapping(formals[i], versionedName);
        }
    }
    
    gamma.printMappings();
    return gamma;
}

// CONVERT WITH GAMMA - Apply both Γ (formal→actual) and symbol table renaming
std::unique_ptr<Expr> convertWithGamma(const std::unique_ptr<Expr>& exp, 
                                       const GammaTable& gamma, 
                                       SymbolTable& table) {
    std::unique_ptr<Expr> result;
    
    switch (exp->type) {
        case VAR: {
            Var* var = static_cast<Var*>(exp.get());
            
            std::string mappedName = gamma.getMapping(var->name);
            if (mappedName != var->name) {
                result = std::make_unique<Var>(mappedName);
                break;
            }
            
            std::string newName = table.getVariableName(var->name);
            result = std::make_unique<Var>(newName);
            break;
        }
        case FUNC_CALL: {
            FuncCall* funcCall = static_cast<FuncCall*>(exp.get());
            std::vector<std::unique_ptr<Expr>> newArgs;
            for (auto& arg : funcCall->args) {
                newArgs.push_back(convertWithGamma(arg, gamma, table));
            }
            result = std::make_unique<FuncCall>(funcCall->name, std::move(newArgs));
            break;
        }
        case NUM: {
            result = exp->clone();
            break;
        }
        case STRING: {
            result = exp->clone();
            break;
        }
        case SET: {
            Set* set = static_cast<Set*>(exp.get());
            std::vector<std::unique_ptr<Expr>> newElements;
            for (auto& elem : set->elements) {
                newElements.push_back(convertWithGamma(elem, gamma, table));
            }
            result = std::make_unique<Set>(std::move(newElements));
            break;
        }
        case MAP: {
            Map* map = static_cast<Map*>(exp.get());
            std::vector<std::pair<std::unique_ptr<Var>, std::unique_ptr<Expr>>> newPairs;
            for (auto& pair : map->pairs) {
                auto keyAsExpr = std::unique_ptr<Expr>(pair.first->clone().release());
                auto convertedKey = convertWithGamma(keyAsExpr, gamma, table);
                auto newKey = std::unique_ptr<Var>(static_cast<Var*>(convertedKey.release()));
                auto newValue = convertWithGamma(pair.second, gamma, table);
                newPairs.emplace_back(std::move(newKey), std::move(newValue));
            }
            result = std::make_unique<Map>(std::move(newPairs));
            break;
        }
        case TUPLE: {
            Tuple* tuple = static_cast<Tuple*>(exp.get());
            std::vector<std::unique_ptr<Expr>> newElements;
            for (auto& elem : tuple->elements) {
                newElements.push_back(convertWithGamma(elem, gamma, table));
            }
            result = std::make_unique<Tuple>(std::move(newElements));
            break;
        }
        case BINARY_OP: {
            BinaryOp* binOp = static_cast<BinaryOp*>(exp.get());
            auto newLeft = convertWithGamma(binOp->left, gamma, table);
            auto newRight = convertWithGamma(binOp->right, gamma, table);
            result = std::make_unique<BinaryOp>(binOp->opType, std::move(newLeft), std::move(newRight));
            break;
        }
        case UNARY_OP: {
            UnaryOp* unaryOp = static_cast<UnaryOp*>(exp.get());
            auto newOperand = convertWithGamma(unaryOp->operand, gamma, table);
            result = std::make_unique<UnaryOp>(unaryOp->opType, std::move(newOperand));
            break;
        }
        case QUANTIFIED_EXPR: {
            QuantifiedExpr* quantExpr = static_cast<QuantifiedExpr*>(exp.get());
            auto newCollection = convertWithGamma(quantExpr->collection, gamma, table);
            auto newCondition = convertWithGamma(quantExpr->condition, gamma, table);
            result = std::make_unique<QuantifiedExpr>(quantExpr->quantifier, quantExpr->variable, 
                                                    std::move(newCollection), std::move(newCondition));
            break;
        }
        case FIELD_ACCESS: {
            FieldAccess* fieldAccess = static_cast<FieldAccess*>(exp.get());
            auto newObject = convertWithGamma(fieldAccess->object, gamma, table);
            result = std::make_unique<FieldAccess>(std::move(newObject), fieldAccess->fieldName);
            break;
        }
        case OBJECT_CONSTRUCTOR: {
            ObjectConstructor* objConst = static_cast<ObjectConstructor*>(exp.get());
            std::vector<std::pair<std::string, std::unique_ptr<Expr>>> newFields;
            for (auto& field : objConst->fields) {
                newFields.emplace_back(field.first, convertWithGamma(field.second, gamma, table));
            }
            result = std::make_unique<ObjectConstructor>(objConst->typeName, std::move(newFields));
            break;
        }
        case PRIME_VAR: {
            PrimeVar* primeVar = static_cast<PrimeVar*>(exp.get());
            std::string primedName = primeVar->base + "_prime";
            
            std::string mappedName = gamma.getMapping(primedName);
            if (mappedName != primedName) {
                result = std::make_unique<Var>(mappedName);
                break;
            }
            
            std::string newName = table.getVariableName(primedName);
            result = std::make_unique<Var>(newName);
            break;
        }
        default:
            result = exp->clone();
            break;
    }
    
    return result;
}

// Enhanced addthedashexpr for prime variable handling
std::unique_ptr<Expr> addthedashexpr(const std::unique_ptr<Expr>& exp) {
    std::unique_ptr<Expr> result;
    
    switch (exp->type) {
        case VAR: {
            Var* var = static_cast<Var*>(exp.get());
            result = std::make_unique<PrimeVar>(var->name);
            break;
        }
        case FUNC_CALL: {
            FuncCall* funcCall = static_cast<FuncCall*>(exp.get());
            std::vector<std::unique_ptr<Expr>> newArgs;
            for (auto& arg : funcCall->args) {
                newArgs.push_back(addthedashexpr(arg));
            }
            result = std::make_unique<FuncCall>(funcCall->name, std::move(newArgs));
            break;
        }
        case PRIME_VAR: {
            result = exp->clone();
            break;
        }
        default:
            result = exp->clone();
            break;
    }
    
    return result;
}

std::unique_ptr<Expr> removethedashexpr(const std::unique_ptr<Expr>& exp) {
    std::unique_ptr<Expr> result;
    
    switch (exp->type) {
        case VAR: {
            Var* var = static_cast<Var*>(exp.get());
            std::string newName = var->name;
            if (newName.length() >= 4 && newName.substr(newName.length() - 4) == "_old") {
                newName = newName.substr(0, newName.length() - 4);
            }
            result = std::make_unique<Var>(newName);
            break;
        }
        case PRIME_VAR: {
            PrimeVar* primeVar = static_cast<PrimeVar*>(exp.get());
            result = std::make_unique<Var>(primeVar->base);
            break;
        }
        case FUNC_CALL: {
            FuncCall* funcCall = static_cast<FuncCall*>(exp.get());
            std::vector<std::unique_ptr<Expr>> newArgs;
            for (auto& arg : funcCall->args) {
                newArgs.push_back(removethedashexpr(arg));
            }
            result = std::make_unique<FuncCall>(funcCall->name, std::move(newArgs));
            break;
        }
        default:
            result = exp->clone();
            break;
    }
    
    return result;
}

// EMIT TYPED INPUT
void emitTypedInput(std::vector<std::unique_ptr<Stmt>>& program_stmts, 
                   const std::string& varName, 
                   const std::string& typeName) {
    std::cout << "    emit Assign(" << varName << ", input<" << typeName << ">())" << std::endl;
    
    std::vector<std::unique_ptr<Expr>> inputArgs;
    inputArgs.push_back(std::make_unique<Var>(varName));
    
    auto inputCall = std::make_unique<FuncCall>("input", std::move(inputArgs));
    auto inputStmt = std::make_unique<FuncCallStmt>(std::move(inputCall));
    program_stmts.push_back(std::move(inputStmt));
}

// MAIN TESTGEN ALGORITHM - EXACT IMPLEMENTATION WITH BLOCK-TAGGED SSA + SNAPSHOTS
std::unique_ptr<Program> convertExplicit(const std::unique_ptr<Spec>& spec, 
                                        const std::vector<TestStringElement>& testString = {}) {
    std::vector<std::unique_ptr<Stmt>> program_stmts;
    auto mainTable = std::make_unique<SymbolTable>();
    
    std::cout << "=== GENERATEATC(TS, Spec) - EXACT POSTER IMPLEMENTATION ===" << std::endl;
    std::cout << "Spec.apis: " << spec->apis.size() << std::endl;
    std::cout << "Spec.inits: " << spec->inits().size() << std::endl;
    std::cout << "Spec.functions: " << spec->functions.size() << std::endl;
    
    // STEP 1: INITS FIRST WITH "init" TAG
    std::cout << "\n=== STEP 1: Processing Spec.Inits ===" << std::endl;
    auto initTable = SymbolTable::enterScope(std::move(mainTable), "init");
    for (const auto& init : spec->inits()) {
        std::cout << "Processing Init(" << init->var->name << ", expr)" << std::endl;
        
        GammaTable emptyGamma;
        auto convertedExpr = convertWithGamma(init->expr, emptyGamma, *initTable);
        auto assignStmt = std::make_unique<Assign>(
            std::unique_ptr<Var>(static_cast<Var*>(init->var->clone().release())),
            std::move(convertedExpr)
        );
        program_stmts.push_back(std::move(assignStmt));
        
        initTable->addGlobalMapping(init->var->name);
        std::cout << "  emit Assign(" << init->var->name << ", CONVERT(expr))" << std::endl;
    }
    mainTable = initTable->exitScope();
    
    // STEP 2: FOR EACH t IN TS
    std::cout << "\n=== STEP 2: For each t in TS ===" << std::endl;
    
    std::vector<TestStringElement> ts = testString;
    if (ts.empty()) {
        std::cout << "No TS provided, creating default TS from all APIs" << std::endl;
        for (const auto& api : spec->apis) {
            ts.emplace_back(api->call->call->name);
        }
    }
    
    for (const auto& t : ts) {
        std::cout << "\n--- For t = " << t.fname << " in TS ---" << std::endl;
        
        for (size_t i = 0; i < spec->apis.size(); ++i) {
            const auto& B = spec->apis[i];
            
            if (B->call->call->name != t.fname) {
                std::cout << "  Skipping API " << i << ": " << B->call->call->name 
                         << " (doesn't match " << t.fname << ")" << std::endl;
                continue;
            }
            
            std::cout << "\n  === Processing Block B" << i << ": " << B->call->call->name << " ===" << std::endl;
            
            // Enter scope WITH BLOCK TAG
            std::cout << "  a) Enter scope" << std::endl;
            std::string blockTag = "b" + std::to_string(i);
            auto apiTable = SymbolTable::enterScope(std::move(mainTable), blockTag);
            
            // Build Γ
            std::cout << "  b) Build Γ from FuncDecl formals to APIcall actuals" << std::endl;
            FuncDecl* funcDecl = findFunctionDeclaration(spec->functions, B->call->call->name);
            GammaTable gamma = buildGammaTable(funcDecl, B->call->call.get(), *apiTable);
            
            // For each actual
            std::cout << "  c) For each actual a in B.call.A:" << std::endl;
            auto funcCall = B->call->call.get();
            for (size_t j = 0; j < funcCall->args.size(); ++j) {
                if (funcCall->args[j]->type == VAR) {
                    Var* a = static_cast<Var*>(funcCall->args[j].get());
                    
                    std::string aPrime = apiTable->ensureVariable(a->name);
                    std::cout << "    let " << a->name << "' = GETNEWVAR() → " << aPrime << std::endl;
                    
                    std::string typeName = "unknown";
                    if (funcDecl && j < funcDecl->paramTypes.size()) {
                        typeName = getTypeName(funcDecl->paramTypes[j].get());
                    }
                    emitTypedInput(program_stmts, aPrime, typeName);
                    
                    gamma.setMapping(a->name, aPrime);
                }
            }
            
            // assume
            std::cout << "  d) assume ← CONVERT(B.pre, Γ)" << std::endl;
            if (B->pre) {
                auto convertedPre = convertWithGamma(B->pre, gamma, *apiTable);
                std::vector<std::unique_ptr<Expr>> assumeArgs;
                assumeArgs.push_back(std::move(convertedPre));
                auto assumeCall = std::make_unique<FuncCall>("assume", std::move(assumeArgs));
                auto assumeStmt = std::make_unique<FuncCallStmt>(std::move(assumeCall));
                program_stmts.push_back(std::move(assumeStmt));
                std::cout << "    emit assume(CONVERT(B.pre, Γ))" << std::endl;
            }
            
            // SNAPSHOT GLOBALS: G_old = G (AFTER assume, BEFORE API call)
            std::cout << "  d.5) Snapshot globals: G_old = G" << std::endl;
            for (const auto& g : spec->globals) {
                std::vector<std::unique_ptr<Expr>> eqArgs;
                eqArgs.push_back(std::make_unique<Var>(g->name + "_old"));
                eqArgs.push_back(std::make_unique<Var>(g->name));
                auto eq = std::make_unique<FuncCall>("=", std::move(eqArgs));
                program_stmts.push_back(std::make_unique<FuncCallStmt>(std::move(eq)));
                std::cout << "    emit " << g->name << "_old = " << g->name << std::endl;
            }
            
            // call
            std::cout << "  e) call ← CONVERT(B.call, Γ)" << std::endl;
            auto apiCallAsExpr = std::unique_ptr<Expr>(B->call->call->clone().release());
            auto convertedApiCall = convertWithGamma(apiCallAsExpr, gamma, *apiTable);
            auto apiCallStmt = std::make_unique<FuncCallStmt>(
                std::unique_ptr<FuncCall>(static_cast<FuncCall*>(convertedApiCall.release()))
            );
            program_stmts.push_back(std::move(apiCallStmt));
            std::cout << "    emit call(CONVERT(B.call, Γ))" << std::endl;
            
            // assert with snapshot rewrite
            std::cout << "  f) assert ← CONVERT(B.post, Γ) with snapshot rewrite" << std::endl;
            if (B->post.expr) {
                auto globalsSet = makeGlobalSet(spec->globals);
                // Map unprimed globals -> G_old, primes -> G
                auto rewritten = rewritePostForSnapshots(B->post.expr, globalsSet);
                // Then apply Γ + SSA renaming in the current apiTable
                auto convertedPost = convertWithGamma(rewritten, gamma, *apiTable);
                std::vector<std::unique_ptr<Expr>> assertArgs;
                assertArgs.push_back(std::move(convertedPost));
                auto assertCall = std::make_unique<FuncCall>("assert", std::move(assertArgs));
                auto assertStmt = std::make_unique<FuncCallStmt>(std::move(assertCall));
                program_stmts.push_back(std::move(assertStmt));
                std::cout << "    emit assert(CONVERT(B.post_rewritten, Γ))" << std::endl;
            }
            
            // Exit scope
            std::cout << "  g) Exit scope" << std::endl;
            mainTable = apiTable->exitScope();
            
            std::cout << "  === Completed Block B" << i << " ===" << std::endl;
        }
    }
    
    std::cout << "\n=== GENERATEATC COMPLETE ===" << std::endl;
    std::cout << "Generated " << program_stmts.size() << " statements total" << std::endl;
    
    return std::make_unique<Program>(std::move(program_stmts));
}

// BACKWARD COMPATIBILITY - Keep original convert function working WITH BLOCK-TAGGED SSA + SNAPSHOTS
std::unique_ptr<Expr> convert1(const std::unique_ptr<Expr>& exp, SymbolTable& table) {
    GammaTable emptyGamma;
    return convertWithGamma(exp, emptyGamma, table);
}

std::unique_ptr<Program> convert(const std::unique_ptr<Spec>& spec) {
    std::vector<std::unique_ptr<Stmt>> program_stmts;
    auto mainTable = std::make_unique<SymbolTable>();
    
    std::cout << "=== TESTGEN ALGORITHM START ===" << std::endl;
    std::cout << "Number of APIs: " << spec->apis.size() << std::endl;
    std::cout << "Number of Inits: " << spec->inits().size() << std::endl;
    
    // STEP 1: INITS FIRST WITH "init" TAG
    std::cout << "\n=== STEP 1: Processing Inits ===" << std::endl;
    auto initTable = SymbolTable::enterScope(std::move(mainTable), "init");
    for (const auto& init : spec->inits()) {
        auto convertedExpr = convert1(init->expr, *initTable);
        auto assignStmt = std::make_unique<Assign>(
            std::unique_ptr<Var>(static_cast<Var*>(init->var->clone().release())),
            std::move(convertedExpr)
        );
        program_stmts.push_back(std::move(assignStmt));
        
        initTable->addGlobalMapping(init->var->name);
        std::cout << "  Added init for: " << init->var->name << std::endl;
    }
    mainTable = initTable->exitScope();
    
    // STEP 2: Process APIs WITH BLOCK TAGS + SNAPSHOTS
    std::cout << "\n=== STEP 2: Processing APIs (TS × Spec.blocks) ===" << std::endl;
    
    for (size_t i = 0; i < spec->apis.size(); ++i) {
        const auto& api = spec->apis[i];
        std::cout << "\n--- Processing API " << i << ": " << api->call->call->name << " ---" << std::endl;
        
        // Enter scope WITH BLOCK TAG
        std::string blockTag = "b" + std::to_string(i);
        auto apiTable = SymbolTable::enterScope(std::move(mainTable), blockTag);
        
        std::cout << "Building Γ (formal→actual mapping):" << std::endl;
        auto funcCall = api->call->call.get();
        
        std::cout << "Generating inputs for " << funcCall->args.size() << " arguments:" << std::endl;
        for (size_t j = 0; j < funcCall->args.size(); ++j) {
            if (funcCall->args[j]->type == VAR) {
                Var* var = static_cast<Var*>(funcCall->args[j].get());
                
                std::string newVarName = apiTable->ensureVariable(var->name);
                std::cout << "  " << var->name << " -> " << newVarName << std::endl;
                
                std::vector<std::unique_ptr<Expr>> inputArgs;
                inputArgs.push_back(std::make_unique<Var>(newVarName));
                auto inputCall = std::make_unique<FuncCall>("input", std::move(inputArgs));
                auto inputStmt = std::make_unique<FuncCallStmt>(std::move(inputCall));
                program_stmts.push_back(std::move(inputStmt));
                
                apiTable->setMapping(var->name, newVarName);
            }
        }
        
        // assume
        std::cout << "Converting precondition..." << std::endl;
        if (api->pre) {
            auto convertedPre = convert1(api->pre, *apiTable);
            std::vector<std::unique_ptr<Expr>> assumeArgs;
            assumeArgs.push_back(std::move(convertedPre));
            auto assumeCall = std::make_unique<FuncCall>("assume", std::move(assumeArgs));
            auto assumeStmt = std::make_unique<FuncCallStmt>(std::move(assumeCall));
            program_stmts.push_back(std::move(assumeStmt));
            std::cout << "  Added assume statement" << std::endl;
        }
        
        // SNAPSHOT GLOBALS: G_old = G (AFTER assume, BEFORE API call)
        std::cout << "Taking snapshots of globals..." << std::endl;
        for (const auto& g : spec->globals) {
            std::vector<std::unique_ptr<Expr>> eqArgs;
            eqArgs.push_back(std::make_unique<Var>(g->name + "_old"));
            eqArgs.push_back(std::make_unique<Var>(g->name));
            auto eq = std::make_unique<FuncCall>("=", std::move(eqArgs));
            program_stmts.push_back(std::make_unique<FuncCallStmt>(std::move(eq)));
            std::cout << "  " << g->name << "_old = " << g->name << std::endl;
        }
        
        // call
        std::cout << "Converting API call..." << std::endl;
        auto apiCallAsExpr = std::unique_ptr<Expr>(api->call->call->clone().release());
        auto convertedApiCall = convert1(apiCallAsExpr, *apiTable);
        auto apiCallStmt = std::make_unique<FuncCallStmt>(
            std::unique_ptr<FuncCall>(static_cast<FuncCall*>(convertedApiCall.release()))
        );
        program_stmts.push_back(std::move(apiCallStmt));
        std::cout << "  Added API call statement" << std::endl;
        
        // assert with snapshot rewrite
        std::cout << "Converting postcondition with snapshot semantics..." << std::endl;
        if (api->post.expr) {
            auto globalsSet = makeGlobalSet(spec->globals);
            // Map unprimed globals -> G_old, primes -> G
            auto rewritten = rewritePostForSnapshots(api->post.expr, globalsSet);
            // Then apply Γ + SSA renaming in the current apiTable
            auto convertedPost = convert1(rewritten, *apiTable);
            
            std::vector<std::unique_ptr<Expr>> assertArgs;
            assertArgs.push_back(std::move(convertedPost));
            auto assertCall = std::make_unique<FuncCall>("assert", std::move(assertArgs));
            auto assertStmt = std::make_unique<FuncCallStmt>(std::move(assertCall));
            program_stmts.push_back(std::move(assertStmt));
            std::cout << "  Added assert statement (with snapshot rewrite)" << std::endl;
        }
        
        mainTable = apiTable->exitScope();
        std::cout << "--- Completed API " << i << " ---" << std::endl;
    }
    
    std::cout << "\n=== TESTGEN ALGORITHM COMPLETE ===" << std::endl;
    std::cout << "Generated " << program_stmts.size() << " statements" << std::endl;
    
    return std::make_unique<Program>(std::move(program_stmts));
}

#endif // ALGO_HPP
