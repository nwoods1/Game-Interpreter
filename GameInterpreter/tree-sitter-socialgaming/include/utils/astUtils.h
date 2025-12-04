#pragma once
#include <string>
#include <string_view>
#include <cctype>
#include <ranges>
#include <algorithm>
#include <vector>

#include <cpp-tree-sitter.h>  



inline std::string trim_quotes(std::string_view s) {
    if (s.size() >= 2 && s.front()=='"' && s.back()=='"')
        return std::string{s.substr(1, s.size()-2)};
    return std::string{s};
}

inline std::string text_of(const ts::Node& n, std::string_view src) {
    return std::string{ n.getSourceRange(src) };
}

inline int to_int(std::string_view s) {
    size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return std::stoi(std::string{s.substr(i)});
}

inline bool to_bool(std::string_view s) {
    return s == "true";
}


inline ts::Node unwrap_expr(ts::Node n) {
    if (n.isNull() || n.getType() != "expression") return n;

    auto children = ts::Children{n};
    auto it = std::ranges::find_if(children, [](const ts::Node& c){ return c.isNamed(); });
    return (it == std::end(children)) ? n : *it;
}

inline std::pair<int,int> read_number_range_from(const ts::Node& nr, std::string_view src) {

    int a = 0, b = 0;
    int count = 0;
    
    for (const auto& n : ts::Children{nr}) {
        if (n.getType() == "number") {
            int val = to_int(n.getSourceRange(src));
            if (count == 0) a = val;
            else if (count == 1) b = val;
            count++;
        }
    }
    
    return {a, b};
}

inline std::string read_quoted_string(const ts::Node& q, std::string_view src) {
    if (q.getType() == "string_text") {
        return text_of(q, src);
    }

    if (q.getType() != "quoted_string") {
        return trim_quotes(q.getSourceRange(src));
    }

    std::string out;

    for (const auto& part : ts::Children{q}) {
        if (part.getType() == "string_text") {
            out.append(part.getSourceRange(src));
        }
    }

    return out.empty() ? trim_quotes(q.getSourceRange(src)) : out;
}

inline std::string read_setup_entry_name(const ts::Node& setupRule, std::string_view src) {
    if (ts::Node n = setupRule.getChildByFieldName("name"); !n.isNull()) {
        ts::Node u = unwrap_expr(n);
        return trim_quotes(u.getSourceRange(src));
    }
    for (const auto& c : ts::Children{setupRule}) {
        if (!c.isNamed()) continue;
        const std::string_view t = c.getType();
        if (t == "identifier" || t == "field_identifier" || t == "name") {
            return trim_quotes(c.getSourceRange(src));
        }
        if (t == "object" || t == "block" || t == "setup_body") break;
    }
    return {};
}

static inline void ltrim(std::string& s) {
    size_t i = 0; while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i; s.erase(0, i);
}
static inline void rtrim(std::string& s) {
    size_t i = s.size(); while (i && std::isspace(static_cast<unsigned char>(s[i-1]))) --i; s.erase(i);
}
