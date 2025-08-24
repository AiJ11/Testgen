// test_minimal_simple.cpp
#include "ast.hpp"
#include "algo.hpp"
#include <iostream>

int main() {
    std::cout << "Testing minimal unified AST..." << std::endl;
    
    // Create simple variables
    auto var1 = std::make_unique<Var>("username");
    auto var2 = std::make_unique<Var>("password");
    
    std::cout << "Created variables: " << var1->name << ", " << var2->name << std::endl;
    
    // Test tuple with elements
    std::vector<std::unique_ptr<Expr>> tupleElements;
    tupleElements.push_back(std::make_unique<Var>("x"));
    tupleElements.push_back(std::make_unique<Num>(42));
    
    auto tuple = std::make_unique<Tuple>(std::move(tupleElements));
    std::cout << "Created tuple with " << tuple->elements.size() << " elements" << std::endl;
    
    std::cout << "✅ Minimal AST test passed!" << std::endl;
    return 0;
}
