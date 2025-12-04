#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <utility>
#include <stdexcept>
#include <algorithm>


class Setup {
public:
    struct Entry {
        std::string name;                 
        std::string kind;               
        std::string prompt;             

        std::optional<std::pair<int,int>> range;  
        std::vector<std::pair<std::string,std::string>> choices;                              
        std::optional<std::string> defaultRaw;
    };

    using EntryMap = std::unordered_map<std::string, Entry>;

    Setup() = default;

    void add(Entry e) {
        entries_.erase(e.name);
        entries_.emplace(e.name, std::move(e));
    }

    bool has(const std::string& name) const {
        return entries_.find(name) != entries_.end();
    }

    const Entry& get(const std::string& name) const {
        auto it = entries_.find(name);
        if (it == entries_.end()) {
            throw std::out_of_range("Setup entry not found: " + name);
        }
        return it->second;
    }

    std::vector<std::string> names() const {
        std::vector<std::string> out;
        out.reserve(entries_.size());
        for (const auto& kv : entries_) out.push_back(kv.first);
        std::sort(out.begin(), out.end());
        return out;
    }

    std::string kindOf(const std::string& name) const {
        return has(name) ? get(name).kind : std::string{};
    }

    std::string promptOf(const std::string& name) const {
        return has(name) ? get(name).prompt : std::string{};
    }

    std::optional<std::pair<int,int>> rangeOf(const std::string& name) const {
        return has(name) ? get(name).range : std::optional<std::pair<int,int>>{};
    }

    const std::vector<std::pair<std::string,std::string>>& choicesOf(const std::string& name) const {
        static const std::vector<std::pair<std::string,std::string>> kEmpty;
        return has(name) ? get(name).choices : kEmpty;
    }

    std::optional<std::string> defaultOf(const std::string& name) const {
        return has(name) ? get(name).defaultRaw : std::optional<std::string>{};
    }

   

private:
    EntryMap entries_;
};


