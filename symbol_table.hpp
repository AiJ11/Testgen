#ifndef SYMBOL_TABLE_HPP
#define SYMBOL_TABLE_HPP

#include <string>
#include <unordered_map>
#include <memory>
#include <algorithm>
#include <iostream>

class SymbolTable {
private:
    std::unordered_map<std::string, std::string> variableMap;
    std::unordered_map<std::string, int> variableCounters;
    std::unique_ptr<SymbolTable> parent;
    // NEW: tag to disambiguate scopes, e.g. "b0", "b1", "init"
    std::string scopeTag;

public:
    explicit SymbolTable(std::string tag = "")
        : parent(nullptr), scopeTag(std::move(tag)) {}

    // Move constructor
    SymbolTable(SymbolTable&& other) noexcept
        : variableMap(std::move(other.variableMap))
        , variableCounters(std::move(other.variableCounters))
        , parent(std::move(other.parent))
        , scopeTag(std::move(other.scopeTag)) {}

    // Move assignment
    SymbolTable& operator=(SymbolTable&& other) noexcept {
        if (this != &other) {
            variableMap      = std::move(other.variableMap);
            variableCounters = std::move(other.variableCounters);
            parent           = std::move(other.parent);
            scopeTag         = std::move(other.scopeTag);
        }
        return *this;
    }

    // Delete copy constructor and copy assignment
    SymbolTable(const SymbolTable&) = delete;
    SymbolTable& operator=(const SymbolTable&) = delete;

    // NEW: tag API
    void setScopeTag(const std::string& tag) { scopeTag = tag; }
    const std::string& getScopeTag() const { return scopeTag; }

    // SSA minting now includes the scopeTag
    std::string addVariable(const std::string& varName) {
        int k = variableCounters[varName];
        std::string tag = scopeTag.empty() ? "g" : scopeTag;
        std::string fresh = varName + "_" + tag + "_" + std::to_string(k);
        variableCounters[varName] = k + 1;
        variableMap[varName] = fresh;
        return fresh;
    }

    std::string ensureVariable(const std::string& name) {
        auto it = variableMap.find(name);
        if (it != variableMap.end()) return it->second;
        return addVariable(name);
    }

    // Get the current name for a variable (with suffix if it was renamed)
    std::string getVariableName(const std::string& varName) {
        auto it = variableMap.find(varName);
        if (it != variableMap.end()) {
            return it->second;
        }
        // If not found in current scope, check parent
        if (parent) {
            return parent->getVariableName(varName);
        }
        // If not found anywhere, return original name
        return varName;
    }

    // Check if a variable exists in current scope
    bool hasVariable(const std::string& varName) {
        return variableMap.find(varName) != variableMap.end();
    }

    // Create a new child scope - FIXED VERSION
    std::unique_ptr<SymbolTable> createChildScope() {
        auto child = std::make_unique<SymbolTable>();
        // Don't copy parent, just create empty child
        return child;
    }

    // FIXED: enterScope with tag (this was missing!)
    static std::unique_ptr<SymbolTable> enterScope(std::unique_ptr<SymbolTable> current,
                                                   const std::string& tag) {
        auto child = std::make_unique<SymbolTable>(tag);
        child->parent = std::move(current);
        return child;
    }

    // BACKWARD COMPATIBILITY: enterScope without tag
    static std::unique_ptr<SymbolTable> enterScope(std::unique_ptr<SymbolTable> current) {
        return enterScope(std::move(current), "");
    }

    // Exit current scope (returns parent symbol table)
    std::unique_ptr<SymbolTable> exitScope() {
        return std::move(parent);
    }

    void setMapping(const std::string& from, const std::string& to) { 
        variableMap[from] = to; 
    }

    void copyMappingsFrom(const SymbolTable& other) {
        for (const auto& p : other.variableMap) {
            variableMap[p.first] = p.second;
        }
        for (const auto& p : other.variableCounters) {
            variableCounters[p.first] = std::max(variableCounters[p.first], p.second);
        }
    }

    void clearMappings() { 
        variableMap.clear(); 
    }

    void printMappings() const {
        std::cout << "SymbolTable(" << (scopeTag.empty() ? "g" : scopeTag) << ") mappings:\n";
        for (const auto& p : variableMap) {
            std::cout << "  " << p.first << " -> " << p.second << "\n";
        }
    }

    int getCounter(const std::string& varName) const {
        auto it = variableCounters.find(varName);
        return (it != variableCounters.end()) ? it->second : 0;
    }

    void addGlobalMapping(const std::string& name) {
        if (!variableMap.count(name)) {
            variableMap[name] = name;
        }
    }
};

#endif // SYMBOL_TABLE_HPP
