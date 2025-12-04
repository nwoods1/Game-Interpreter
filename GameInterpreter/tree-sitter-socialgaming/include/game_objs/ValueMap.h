#pragma once

// #include <unordered_map>
#include <map>
#include <string>
#include <optional>
#include <stdexcept>


struct Value{
    std::string kind;
    std::string value;
};

using identifier = std::string;
using expression = Value; // this may change

class IdentifierNotFound : public std::runtime_error {
public:
    IdentifierNotFound(const identifier& id)
    : std::runtime_error("Identifier not found: " + id) 
    {}

private:
};

class ValueMap{
    public: 
        ValueMap(std::map<identifier, expression>& map_entries) : map_entries_(std::move(map_entries)) {}

        ValueMap() : map_entries_(){}

        void insert(identifier ident, expression expr) {
            map_entries_.insert({ident, expr});
        }

        expression get(identifier ident) const {
            if (map_entries_.contains(ident)){
                return map_entries_.at(ident);
            }
            throw IdentifierNotFound(ident);
        }

        void set(identifier ident, expression expr) {
            if (map_entries_.contains(ident)){
                map_entries_[ident];
            }
            else throw IdentifierNotFound(ident);
        }

        const std::map<identifier, expression>& get_map_entries() const {
            return map_entries_;
        }

    private:
        std::map<identifier, expression> map_entries_;
};