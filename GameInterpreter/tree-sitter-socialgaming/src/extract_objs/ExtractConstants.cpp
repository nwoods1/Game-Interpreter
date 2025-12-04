#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <cctype>
#include "ExtractConstants.h"
#include "ValueMap.h"
#include "cpp-tree-sitter.h"

extern "C" { TSLanguage* tree_sitter_socialgaming(); }

Constants ExtractConstants::fromFileConstants(const std::string& pathOrSource) const {

    std::ifstream in(pathOrSource, std::ios::binary);
    std::string source;
    
    if (in) {
        std::ostringstream ss;
        ss << in.rdbuf();
        source = ss.str();
    } else {
        source = pathOrSource;
    }
    
    ts::Language lang = tree_sitter_socialgaming();
    ts::Parser parser(lang);
    ts::Tree tree = parser.parseString(source);
    ts::Node root = tree.getRootNode();
    const std::string_view src = source;

    //look for constants in grammar.json
    ts::Node constantsNode = root.getChildByFieldName("constants");
    if (constantsNode.isNull()) {
        throw std::runtime_error("No constants node found.");
    }

    Constants constants;

    //find first name and that is "map"
    ts::Node valueMapNode = constantsNode.getChildByFieldName("map");
    if(valueMapNode.isNull()){
        throw std::runtime_error("No map node found.");
    }

    // FOR EACH CONSTANT
    for(auto map_entry : ts::Children{valueMapNode}) {
        if(map_entry.getType() != "map_entry"){
            continue;
        }

        //map entry has a name key and name value

        ts::Node keyNode = map_entry.getChildByFieldName("key");
        if(keyNode.isNull()){
            continue;
        }

        ts::Node valNode = map_entry.getChildByFieldName("value");
        if(valNode.isNull()){
            continue;
        }

        //FOR constant
        std::string keyString = trim_quotes(std::string(keyNode.getSourceRange(src)));

        ValueMap valueMap;

        

        // std::cout << "valNodeType:" <<valNode.getType()<< std::endl;
        //valNode is an expression

        ts::Node listLiteralNode = root;
        

        if(valNode.getType() == "expression"){
            for(auto expression : ts::Children{valNode}){
                // std::cout << "expression Type:" << expression.getType()<< std::endl;
                if(expression.getType() == "list_literal"){
                    listLiteralNode = expression;
                    break;
                }
            }
        
        }
        if(listLiteralNode.getType() == "game"){
            throw std::runtime_error("ListLiteralNode not found.");
        }
        // std::cout << "istLiteralNode Type:" << listLiteralNode.getType()<< std::endl;



        ts::Node expressionListNode = listLiteralNode.getChildByFieldName("elements");

        if(expressionListNode.isNull()){
            throw std::runtime_error("expressionListNode not found.");
        }

        // std::cout << "expressionListNode Type:" << expressionListNode.getType()<< std::endl;
        
        //CONSTANT HAS FIELDS
        // "expression_list": grammar can have value "," or name expression
        std::vector<ts::Node> valueMapNodes;
        for(auto expression : ts::Children{expressionListNode}){
            // std::cout << "expression Type:" << expression.getType()<< std::endl;
            
            if(expression.getType() == "," || expression.getType() != "expression"){
                continue;
            }
            

            //value map nodes
            valueMapNodes.push_back(expression);
        }


       int indexForConstantFields = 0;
        for(auto expression : valueMapNodes){
            // std::cout << "expression Type Under valueMapNodes:" << expression.getType()<< std::endl;
            
            ts::Node someValueMap = root;
            for(auto expressionChildren : ts::Children{expression}) {
                // std::cout << "expression children Type:" << expressionChildren.getType()<< std::endl;
                if(expressionChildren.getType() == "value_map") {
                    someValueMap = expressionChildren;
                }
            }

            if(someValueMap.getType() == "game"){
                throw std::runtime_error("someValueMap not found.");
            }

            //assume that constant will only have two fields? name and beats?
            std::map<std::string, std::string> constantFields;
            
            for(auto innerMapEntry : ts::Children{someValueMap}) {
                if(innerMapEntry.getType() != "map_entry"){
                    continue;
                }

                //map entry has a name key and name value

                ts::Node keyNode2 = innerMapEntry.getChildByFieldName("key");
                if(keyNode2.isNull()){
                    continue;
                }

                ts::Node valNode2 = innerMapEntry.getChildByFieldName("value");
                if(valNode2.isNull()){
                    continue;
                }

                std::string key = trim_quotes(std::string(keyNode2.getSourceRange(src)));

                // std::cout << "valNode2 Type:" <<valNode2.getType()<< std::endl;
                //valNode is an expression

                ts::Node expressionChildNode = root;
                

                if(valNode2.getType() == "expression"){
                    for(auto expression : ts::Children{valNode2}){
                        // std::cout << "expression Type:" << expression.getType()<< std::endl;
                        
                        expressionChildNode = expression;
                        break;
                        
                    }
                }
                if(expressionChildNode.getType() == "game"){
                    throw std::runtime_error("expressionChildNode not found.");
                }
                // std::cout << "expressionChildNode Type:" << expressionChildNode.getType()<< std::endl;
                // std::cout << "assigning value:" << std::endl;
                std::string value = trim_quotes(std::string(expressionChildNode.getSourceRange(src)));

                // std::cout << key <<  ": " << value << std::endl;

                valueMap.insert(std::to_string(indexForConstantFields), Value{key, value});
                indexForConstantFields++;
            }
        }
        constants.addConstant(keyString, valueMap);
    }

    return constants;
}



