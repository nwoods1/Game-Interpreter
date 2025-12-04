#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <optional>
#include <stdexcept>
#include <iostream>

#include "../../external/cpp-tree-sitter/include/cpp-tree-sitter.h"  

extern "C" { TSLanguage* tree_sitter_socialgaming(); }

namespace social_gaming::rules {

using ts::Node;

struct Expr {
    std::string text;
};

struct Stmt; 

//statement types
struct ForStmt {
    std::string iterator;  
    Expr iterable;        
    std::vector<Stmt> body;
};

struct ParallelForStmt {
    std::string iterator;  
    Expr iterable;        
    std::vector<Stmt> body;
};

struct MessageStmt {
    Expr players; 
    Expr content;  
};

struct InputChoiceStmt {
    Expr player;               
    Expr prompt;                
    Expr choices;                
    Expr target;                 
    std::optional<Expr> timeout; 
};

struct MatchCase {
    Expr guard;           
    std::vector<Stmt> body;
};

struct MatchStmt {
    Expr target;                
    std::vector<MatchCase> cases;
};

struct DiscardStmt {
    Expr count;    
    Expr source;    
};

struct ExtendStmt {
    Expr target;    
    Expr value;     
};

struct AssignStmt {
    Expr target;    
    Expr value;     
};

struct ScoresStmt {
    Expr keys;     
};

//hold any statement type 
struct Stmt {
    enum class Kind {
        For,
        ParallelFor,
        Message,
        InputChoice,
        Match,
        Discard,
        Extend,
        Assign,
        Scores
    };

    Kind kind;

    std::unique_ptr<ForStmt>          forStmt;
    std::unique_ptr<ParallelForStmt>  parallelForStmt;
    std::unique_ptr<MessageStmt>      messageStmt;
    std::unique_ptr<InputChoiceStmt>  inputChoiceStmt;
    std::unique_ptr<MatchStmt>        matchStmt;
    std::unique_ptr<DiscardStmt>      discardStmt;
    std::unique_ptr<ExtendStmt>       extendStmt;
    std::unique_ptr<AssignStmt>       assignStmt;
    std::unique_ptr<ScoresStmt>       scoresStmt;

    //methods for constructing specific statement kinds
    static Stmt makeFor(ForStmt s) {
        Stmt stmt;
        stmt.kind = Kind::For;
        stmt.forStmt = std::make_unique<ForStmt>(std::move(s));
        return stmt;
    }

    static Stmt makeParallelFor(ParallelForStmt s) {
        Stmt stmt;
        stmt.kind = Kind::ParallelFor;
        stmt.parallelForStmt = std::make_unique<ParallelForStmt>(std::move(s));
        return stmt;
    }

    static Stmt makeMessage(MessageStmt s) {
        Stmt stmt;
        stmt.kind = Kind::Message;
        stmt.messageStmt = std::make_unique<MessageStmt>(std::move(s));
        return stmt;
    }

    static Stmt makeInputChoice(InputChoiceStmt s) {
        Stmt stmt;
        stmt.kind = Kind::InputChoice;
        stmt.inputChoiceStmt = std::make_unique<InputChoiceStmt>(std::move(s));
        return stmt;
    }

    static Stmt makeMatch(MatchStmt s) {
        Stmt stmt;
        stmt.kind = Kind::Match;
        stmt.matchStmt = std::make_unique<MatchStmt>(std::move(s));
        return stmt;
    }

    static Stmt makeDiscard(DiscardStmt s) {
        Stmt stmt;
        stmt.kind = Kind::Discard;
        stmt.discardStmt = std::make_unique<DiscardStmt>(std::move(s));
        return stmt;
    }

    static Stmt makeExtend(ExtendStmt s) {
        Stmt stmt;
        stmt.kind = Kind::Extend;
        stmt.extendStmt = std::make_unique<ExtendStmt>(std::move(s));
        return stmt;
    }

    static Stmt makeAssign(AssignStmt s) {
        Stmt stmt;
        stmt.kind = Kind::Assign;
        stmt.assignStmt = std::make_unique<AssignStmt>(std::move(s));
        return stmt;
    }

    static Stmt makeScores(ScoresStmt s) {
        Stmt stmt;
        stmt.kind = Kind::Scores;
        stmt.scoresStmt = std::make_unique<ScoresStmt>(std::move(s));
        return stmt;
    }
};

struct RulesProgram {
    std::vector<Stmt> body;
};

//extracts text from a ast node
inline Expr makeExprFromNode(Node n, std::string_view src) {
    Expr e;
    e.text = std::string(n.getSourceRange(src));
    return e;
}

//finds the "body" part of a block node
inline Node getBlockBody(Node n) {
    if (n.isNull()) {
        return n;
    }

    if (n.getType() == "body") {
        return n;  
    }

    Node body = n.getChildByFieldName("body");
    if (!body.isNull()) {
        return body;
    }


    Node lastNamed{TSNode{}};
    for (auto child : ts::Children{n}) {
        if (child.isNamed()) {
            lastNamed = child;
        }
    }
    if (!lastNamed.isNull()) {
        return lastNamed;
    }

    return n;
}

inline std::vector<Stmt> parseBlock(Node bodyNode, std::string_view src); 

//parses a for statement from its AST node and returns the corresponding ForStmt object
inline ForStmt parseFor(Node n, std::string_view src) {
    ForStmt result;

    Node elementNode = n.getChildByFieldName("element");
    Node listNode    = n.getChildByFieldName("list");
    Node bodyNode    = n.getChildByFieldName("body");

    if (elementNode.isNull() || listNode.isNull() || bodyNode.isNull()) {
        throw std::runtime_error("parseFor: missing element/list/body");
    }

    result.iterator = std::string(elementNode.getSourceRange(src));
    result.iterable = makeExprFromNode(listNode, src);
    result.body     = parseBlock(getBlockBody(bodyNode), src);
    return result;
}

//parses a parallel for statement from its AST node and returns the corresponding ParallelForStmt object
inline ParallelForStmt parseParallelFor(Node n, std::string_view src) {
    ParallelForStmt result;

    Node elementNode = n.getChildByFieldName("element");
    Node listNode    = n.getChildByFieldName("list");
    Node bodyNode    = n.getChildByFieldName("body");

    if (elementNode.isNull() || listNode.isNull() || bodyNode.isNull()) {
        throw std::runtime_error("parseParallelFor: missing element/list/body");
    }

    result.iterator = std::string(elementNode.getSourceRange(src));
    result.iterable = makeExprFromNode(listNode, src);
    result.body     = parseBlock(getBlockBody(bodyNode), src);
    return result;
}

//parses a message statement from its AST node and returns the corresponding MessageStmt object
inline MessageStmt parseMessage(Node n, std::string_view src) {
    MessageStmt m;

    Node playersNode = n.getChildByFieldName("players");
    Node contentNode = n.getChildByFieldName("content");

    if (playersNode.isNull() || contentNode.isNull()) {
        throw std::runtime_error("parseMessage: missing players/content");
    }

    m.players = makeExprFromNode(playersNode, src);
    m.content = makeExprFromNode(contentNode, src);
    return m;
}

//parses an input_choice statement from its AST node and returns the corresponding InputChoiceStmt object
inline InputChoiceStmt parseInputChoice(Node n, std::string_view src) {
    InputChoiceStmt ic;

    Node playerNode  = n.getChildByFieldName("player");
    Node promptNode  = n.getChildByFieldName("prompt");
    Node choicesNode = n.getChildByFieldName("choices");
    Node targetNode  = n.getChildByFieldName("target");
    Node timeoutNode = n.getChildByFieldName("timeout"); // may be null

    if (playerNode.isNull() || promptNode.isNull() ||
        choicesNode.isNull() || targetNode.isNull()) {
        throw std::runtime_error("parseInputChoice: missing required fields");
    }

    ic.player  = makeExprFromNode(playerNode, src);
    ic.prompt  = makeExprFromNode(promptNode, src);
    ic.choices = makeExprFromNode(choicesNode, src);
    ic.target  = makeExprFromNode(targetNode, src);

    if (!timeoutNode.isNull()) {
        ic.timeout = makeExprFromNode(timeoutNode, src);
    }

    return ic;
}

//parses a match statement from its AST node and returns the corresponding MatchStmt object
inline MatchStmt parseMatch(Node n, std::string_view src) {
    MatchStmt result;

    Node targetNode = n.getChildByFieldName("target");
    if (targetNode.isNull()) {
        throw std::runtime_error("parseMatch: missing target");
    }

    result.target = makeExprFromNode(targetNode, src);

    for (auto child : ts::Children{n}) {
        if (!child.isNamed()) continue;
        if (child.getType() != "match_entry") continue;

        MatchCase mc;

        Node guardNode = child.getChildByFieldName("guard");
        Node bodyNode  = child.getChildByFieldName("body");

        if (guardNode.isNull() || bodyNode.isNull()) {
            throw std::runtime_error("parseMatch: bad match_entry");
        }

        mc.guard = makeExprFromNode(guardNode, src);
        mc.body  = parseBlock(getBlockBody(bodyNode), src);

        result.cases.push_back(std::move(mc));
    }

    return result;
}

//parses a discard statement from its AST node and returns the corresponding DiscardStmt object
inline DiscardStmt parseDiscard(Node n, std::string_view src) {
    DiscardStmt d;

    Node countNode  = n.getChildByFieldName("count");
    Node sourceNode = n.getChildByFieldName("source");

    if (countNode.isNull() || sourceNode.isNull()) {
        throw std::runtime_error("parseDiscard: missing count/source");
    }

    d.count  = makeExprFromNode(countNode, src);
    d.source = makeExprFromNode(sourceNode, src);
    return d;
}

//parses an extend statement from its AST node and returns the corresponding ExtendStmt object
inline ExtendStmt parseExtend(Node n, std::string_view src) {
    ExtendStmt e;

    Node targetNode = n.getChildByFieldName("target");
    Node valueNode  = n.getChildByFieldName("value");

    if (targetNode.isNull() || valueNode.isNull()) {
        throw std::runtime_error("parseExtend: missing target/value");
    }

    e.target = makeExprFromNode(targetNode, src);
    e.value  = makeExprFromNode(valueNode, src);
    return e;
}

//parses an extend statement from its AST node and returns the corresponding ExtendStmt object
inline AssignStmt parseAssign(Node n, std::string_view src) {
    AssignStmt a;

    Node targetNode = n.getChildByFieldName("target");
    Node valueNode  = n.getChildByFieldName("value");

    if (targetNode.isNull() || valueNode.isNull()) {
        throw std::runtime_error("parseAssign: missing target/value");
    }

    a.target = makeExprFromNode(targetNode, src);
    a.value  = makeExprFromNode(valueNode, src);
    return a;
}

//parses a scores statement from its AST node and returns the corresponding ScoresStmt object
inline ScoresStmt parseScores(Node n, std::string_view src) {
    ScoresStmt s;

    Node keysNode = n.getChildByFieldName("keys");
    if (keysNode.isNull()) {
        throw std::runtime_error("parseScores: missing keys");
    }

    s.keys = makeExprFromNode(keysNode, src);
    return s;
}


//routes ast nodes to the appropriate statement parser based on node type
inline Stmt parseStmt(Node n, std::string_view src) {
    auto type = n.getType();

    if (type == "for") {
        return Stmt::makeFor(parseFor(n, src));
    } else if (type == "parallel_for") {
        return Stmt::makeParallelFor(parseParallelFor(n, src));
    } else if (type == "message") {
        return Stmt::makeMessage(parseMessage(n, src));
    } else if (type == "input_choice") {
        return Stmt::makeInputChoice(parseInputChoice(n, src));
    } else if (type == "match") {
        return Stmt::makeMatch(parseMatch(n, src));
    } else if (type == "discard") {
        return Stmt::makeDiscard(parseDiscard(n, src));
    } else if (type == "extend") {
        return Stmt::makeExtend(parseExtend(n, src));
    } else if (type == "assignment") {
        return Stmt::makeAssign(parseAssign(n, src));
    } else if (type == "scores") {
        return Stmt::makeScores(parseScores(n, src));
    }


    auto sexpr = n.getSExpr();
    std::cerr << "Unknown rules statement node type: " << type
              << "\nNode S-Expr: " << sexpr.get() << "\n";
    throw std::runtime_error("parseStmt: unknown node type in rules");
}

//parses a block of statements from its AST node and returns a vector of Stmt objects
inline std::vector<Stmt> parseBlock(Node bodyNode, std::string_view src) {
    std::vector<Stmt> out;


    for (auto child : ts::Children{bodyNode}) {
        if (!child.isNamed()) continue;

        if (child.getType() == "comment") continue;

        Node stmtNode = child;
        if (stmtNode.getType() == "rule") {
            Node inner{TSNode{}};
            for (auto ch : ts::Children{stmtNode}) {
                if (!ch.isNamed()) continue;
                if (ch.getType() == "comment") continue;
                inner = ch;
                break;
            }
            if (!inner.isNull()) {
                stmtNode = inner;
            }
        }

        if (stmtNode.getType() == "comment") continue;

        out.push_back(parseStmt(stmtNode, src));
    }

    return out;
}


//finds the "rules" part of a game node
inline Node findRulesNode(Node root) {
    Node rulesNode = root.getChildByFieldName("rules");
    return rulesNode;
}

//parses a rules program from its root AST node and returns the corresponding RulesProgram object
inline RulesProgram parseRulesFromRoot(Node root, std::string_view src) {
    if (root.isNull()) {
        throw std::runtime_error("parseRulesFromRoot: root is null");
    }

    if (root.getType() != "game") {
        std::cerr << "Warning: root node type is '" << root.getType()
                  << "', expected 'game'.\n";
    }

    Node rulesNode = findRulesNode(root);
    if (rulesNode.isNull()) {
        throw std::runtime_error("No `rules` node found in game file.");
    }

    Node bodyNode = rulesNode.getChildByFieldName("body");
    if (bodyNode.isNull()) {
        throw std::runtime_error("`rules` node has no body field.");
    }

    RulesProgram prog;
    prog.body = parseBlock(getBlockBody(bodyNode), src);
    return prog;
}

//main entry point: parses a rules program from source code string and returns the corresponding RulesProgram object
inline RulesProgram parseRulesFromSource(std::string_view source) {
    ts::Language lang{tree_sitter_socialgaming()};
    ts::Parser parser{lang};
    auto tree = parser.parseString(source);

    Node root = tree.getRootNode();
    return parseRulesFromRoot(root, source);
}

}  