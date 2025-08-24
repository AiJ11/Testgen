#ifndef MINIMAL_ENTRY_HPP
#define MINIMAL_ENTRY_HPP

#include "../ast.hpp"
#include "../symbol_table.hpp"
#include <memory>
#include <vector>

std::unique_ptr<Spec> createSimpleSpec() {
    // Create globals
    std::vector<std::unique_ptr<Decl>> globals;
    
    auto uDecl = std::make_unique<Decl>("U", std::make_unique<MapType>(
        std::make_unique<TypeConst>("string"), 
        std::make_unique<TypeConst>("string")
    ));
    globals.push_back(std::move(uDecl));
    
    auto sDecl = std::make_unique<Decl>("S", std::make_unique<MapType>(
        std::make_unique<TypeConst>("string"),
        std::make_unique<TupleType>(std::vector<std::unique_ptr<TypeExpr>>{
            std::make_unique<TypeConst>("string"),
            std::make_unique<TypeConst>("string")
        })
    ));
    globals.push_back(std::move(sDecl));
    
    // Create empty inits
    std::vector<std::unique_ptr<Init>> inits;
    
    // Create function declarations
    std::vector<std::unique_ptr<FuncDecl>> functions;
    
    std::vector<std::unique_ptr<TypeExpr>> loginParams;
    loginParams.push_back(std::make_unique<TypeConst>("string"));
    loginParams.push_back(std::make_unique<TypeConst>("string"));
    
    auto loginDecl = std::make_unique<FuncDecl>("login", std::move(loginParams),
        std::make_pair(HTTPResponseCode::OK_200, std::make_unique<TypeConst>("string")));
    functions.push_back(std::move(loginDecl));
    
    // Create APIs
    std::vector<std::unique_ptr<API>> apis;
    
    // Simple precondition: U not contains username
    std::vector<std::unique_ptr<Expr>> notInArgs;
    notInArgs.push_back(std::make_unique<Var>("username"));
    notInArgs.push_back(std::make_unique<Var>("U"));
    auto precondition = std::make_unique<FuncCall>("not in", std::move(notInArgs));
    
    // API call: login(username, password)
    std::vector<std::unique_ptr<Expr>> callArgs;
    callArgs.push_back(std::make_unique<Var>("username"));
    callArgs.push_back(std::make_unique<Var>("password"));
    auto funcCall = std::make_unique<FuncCall>("login", std::move(callArgs));
    auto apiCall = std::make_unique<APIcall>(std::move(funcCall), 
        Response(HTTPResponseCode::OK_200, std::make_unique<Var>("token")));
    
    // Postcondition: U[username] = password
    std::vector<std::unique_ptr<Expr>> equalsArgs;
    std::vector<std::unique_ptr<Expr>> accessArgs;
    accessArgs.push_back(std::make_unique<Var>("U"));
    accessArgs.push_back(std::make_unique<Var>("username"));
    equalsArgs.push_back(std::make_unique<FuncCall>("[]", std::move(accessArgs)));
    equalsArgs.push_back(std::make_unique<Var>("password"));
    auto postcondition = std::make_unique<FuncCall>("=", std::move(equalsArgs));
    
    Response post(HTTPResponseCode::OK_200, std::move(postcondition));
    
    auto api = std::make_unique<API>(std::move(precondition), std::move(apiCall), std::move(post));
    apis.push_back(std::move(api));
    
    return std::make_unique<Spec>(std::move(globals), std::move(inits), 
                                  std::move(functions), std::move(apis));
}

#endif // MINIMAL_ENTRY_HPP
