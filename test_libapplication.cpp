#include <iostream>
#include <cassert>
#include <memory>
#include "jsCodeGenerator/jsCodeGen.h"
#include "ast.hpp"
#include "algo.hpp"
#include "library_apispec_examples/heavy_examples/4.hpp"  // Changed: Include 1.hpp
#include "./symbol_table.hpp"
using namespace std;

void test_everything(){
    cout << "=== Testing Heavy Example 1: getStudent API ===" << endl;
    
    vector<unique_ptr<Decl>> globals;
auto uDecl = make_unique<Decl>("U", make_unique<MapType>(
    make_unique<TypeConst>("string"), 
    make_unique<TypeConst>("string")
));

// Fixed: Create tuple types properly
vector<unique_ptr<TypeExpr>> tupleTypes;
tupleTypes.push_back(make_unique<TypeConst>("string"));
tupleTypes.push_back(make_unique<TypeConst>("string"));

auto sDecl = make_unique<Decl>("S", make_unique<MapType>(
    make_unique<TypeConst>("string"),
    make_unique<TupleType>(std::move(tupleTypes))
));

auto tDecl = make_unique<Decl>("T", make_unique<MapType>(
    make_unique<TypeConst>("string"), 
    make_unique<TypeConst>("string")
));

globals.push_back(std::move(uDecl));
globals.push_back(std::move(sDecl));
globals.push_back(std::move(tDecl));
    
    // Create empty inits and functions
    vector<unique_ptr<Init>> inits;
    vector<unique_ptr<FuncDecl>> functions;
    
    // Create APIs using heavy example 1
    vector<unique_ptr<API>> apis;
    SymbolTable symtable;
    
    // Call the heavy example 1
    heavyexample4::example(apis, symtable);
    
    // Create the spec with heavy example 1
    auto spec = make_unique<Spec>(move(globals), move(inits), move(functions), move(apis));
    
    cout << "Yo There" << endl;
    cout << "Heavy Example 1 specification created with " << spec->apis.size() << " APIs" << endl;
    cout << "API: getStudent with complex authorization logic" << endl;
    
    // Convert spec to program
    auto program = convert(spec);
    cout << "Program created with " << program->stmts.size() << " statements" << endl;
    
    // Use ExpoSEVisitor for JavaScript generation
    ExpoSEVisitor visitor;
    cout << "generating expoSE code:" << endl;
    
    // Process each statement
    for (size_t i = 0; i < program->stmts.size(); ++i) {
        cout << "Statement " << i << ": ";
        if (program->stmts[i]->type == FUNC_CALL_STMT) {
            FuncCallStmt* stmt = static_cast<FuncCallStmt*>(program->stmts[i].get());
            cout << stmt->call->name << endl;
            visitor.visitFuncCall(*(stmt->call));
        }
    }
    
    string code = visitor.retrieve();
    cout << "\n=== Generated JavaScript Test Code ===" << endl;
    cout << code << endl;
    cout << "\n✅ Heavy Example 1 test completed!" << endl;
}

int main(){
    test_everything();
    return 0;
}
