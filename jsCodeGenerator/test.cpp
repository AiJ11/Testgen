#include <iostream>
#include <cassert>
#include <memory>
#include "jsCodeGen.h"
#include "../ast.hpp"
#include "../algo.hpp"
using namespace std;

int main(){
    std::vector<std::unique_ptr<Decl>> globals;
    std::unique_ptr<Decl> global1 = std::make_unique<Decl>("U", std::make_unique<MapType>(std::make_unique<TypeConst>("string"), std::make_unique<TypeConst>("string")));
    globals.push_back(std::move(global1));
    
    vector<unique_ptr<Init>> inits;
    unique_ptr<Expr> map1 = std::make_unique<Map>(vector<std::pair<std::unique_ptr<Var>, std::unique_ptr<Expr>>>());
    unique_ptr<Init> init1 = std::make_unique<Init>("U", std::move(map1));
    inits.push_back(std::move(init1));
    
    vector<unique_ptr<FuncDecl>> funcDecls;
    std::vector<std::unique_ptr<TypeExpr>> params;
    params.push_back(std::make_unique<TypeConst>("string"));
    params.push_back(std::make_unique<TypeConst>("string"));
    vector<unique_ptr<TypeExpr>> resp;
    auto signup = make_unique<FuncDecl>("signup", move(params), std::make_pair(HTTPResponseCode::CREATED_201, move(resp)));
    funcDecls.push_back(std::move(signup));
    
    std::vector<std::unique_ptr<TypeExpr>> params1;
    params1.push_back(std::make_unique<TypeConst>("string"));
    params1.push_back(std::make_unique<TypeConst>("string"));
    vector<unique_ptr<TypeExpr>> resp1;
    resp1.push_back(std::make_unique<TypeConst>("Token"));
    auto login = make_unique<FuncDecl>("login", move(params1), std::make_pair(HTTPResponseCode::CREATED_201, move(resp1)));
    funcDecls.push_back(std::move(login));

    vector<unique_ptr<API>> apis;
    
    // First API block
    {
        vector<unique_ptr<Expr>> pre_args;
        pre_args.push_back(std::make_unique<Var>("username"));
        vector<unique_ptr<Expr>> h;
        h.push_back(std::make_unique<Var>("U"));
        pre_args.push_back(std::make_unique<FuncCall>("dom", move(h)));
        
        // OPTION 1: Use FuncCall (old way) - will still work
        auto pre = std::make_unique<FuncCall>("not in", move(pre_args));
        
        // OPTION 2: Use BinaryOp (new way) - more structured
        // auto pre = std::make_unique<BinaryOp>(
        //     BinaryOpType::IN,
        //     std::make_unique<Var>("username"),
        //     std::make_unique<FuncCall>("dom", move(h))
        // );
        // auto pre_wrapped = std::make_unique<UnaryOp>(UnaryOpType::NOT, move(pre));

        vector<unique_ptr<Expr>> call_args1;
        call_args1.push_back(std::make_unique<Var>("username"));
        call_args1.push_back(std::make_unique<Var>("password"));

        auto call = std::make_unique<APIcall>(make_unique<FuncCall>("signup", move(call_args1)), Response(HTTPResponseCode::CREATED_201, nullptr));
        
        vector<unique_ptr<Expr>> post_args;
        vector<unique_ptr<Expr>> post_args1;
        vector<unique_ptr<Expr>> e2;
        e2.push_back(std::make_unique<Var>("U"));
        post_args1.push_back(std::make_unique<FuncCall>("'", move(e2)));
        post_args1.push_back(std::make_unique<Var>("username"));
        post_args.push_back(make_unique<FuncCall>("[]", move(post_args1)));
        post_args.push_back(std::make_unique<Var>("password"));

        auto api = std::make_unique<API>(std::move(pre), std::move(call), Response(HTTPResponseCode::CREATED_201, make_unique<FuncCall>("=", move(post_args))));
        apis.push_back(std::move(api));
    }
    
    // Second API block with enhanced expressions
    {
        // EXAMPLE: Using new BinaryOp for complex conditions
        auto usernameVar = std::make_unique<Var>("username");
        auto domCall = std::make_unique<FuncCall>("dom", 
            vector<unique_ptr<Expr>>{std::make_unique<Var>("U")});
        
        // Create: username IN dom(U)
        auto inExpr = std::make_unique<BinaryOp>(
            BinaryOpType::IN, 
            std::move(usernameVar), 
            std::move(domCall)
        );
        
        // Create: NOT (username IN dom(U))
        auto pre = std::make_unique<UnaryOp>(UnaryOpType::NOT, std::move(inExpr));

        vector<unique_ptr<Expr>> call_args1;
        call_args1.push_back(std::make_unique<Var>("username"));
        call_args1.push_back(std::make_unique<Var>("password"));

        auto call = std::make_unique<APIcall>(make_unique<FuncCall>("signup", move(call_args1)), Response(HTTPResponseCode::CREATED_201, nullptr));
        
        // EXAMPLE: Using BinaryOp for equality
        auto uprimeVar = std::make_unique<FuncCall>("'", 
            vector<unique_ptr<Expr>>{std::make_unique<Var>("U")});
        auto mapUpdate = std::make_unique<FuncCall>("[]", 
            vector<unique_ptr<Expr>>{
                std::move(uprimeVar),
                std::make_unique<Var>("username")
            });
        
        auto post = std::make_unique<BinaryOp>(
            BinaryOpType::EQUALS,
            std::move(mapUpdate),
            std::make_unique<Var>("password")
        );

        auto api = std::make_unique<API>(std::move(pre), std::move(call), Response(HTTPResponseCode::CREATED_201, std::move(post)));
        apis.push_back(std::move(api));
    }
    
    cout << "Number of APIs: " << apis.size() << "\n";
    
    auto spec = make_unique<Spec>(move(globals), move(inits), move(funcDecls), move(apis));
    
    // Debug: Print the AST
    PrintVisitor visitor;
    spec->accept(visitor);
    
    // Set up symbol tables
    SymbolTable symtable;
    symtable.symtable.insert(Var("U"));
    
    SymbolTable sym1;
    sym1.symtable.insert(Var("username"));
    sym1.symtable.insert(Var("password"));
    symtable.children.push_back(&sym1);
    
    SymbolTable sym2;
    sym2.symtable.insert(Var("username"));
    sym2.symtable.insert(Var("password"));
    symtable.children.push_back(&sym2);
    
    // Convert to program
    Program p = convert(spec.get(), symtable);
    
    // Debug: Print the program
    cout << "\n=== PROGRAM AST ===\n";
    p.accept(visitor);
    
    // Generate JavaScript code
    cout << "\n=== GENERATED JAVASCRIPT ===\n";
    ExpoSECodeGenerator ecg;
    string code = ecg.generateCode(p);
    cout << code << endl;
    
    return 0;
}
