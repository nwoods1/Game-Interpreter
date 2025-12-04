#pragma once


#include <string>
#include <vector>
#include <utility>

class Mode {
    public: 
        Mode(
            const std::string& kind, 
            const std::string& prompt, 
            const std::vector<std::pair<std::string,std::string>>& choices) : kind(kind), prompt(prompt), choices(choices){}
    
        Mode() : kind("enum"), prompt(""), choices(){}

        
        std::string getKind() const{
            return kind;
        }
        
        std::string getPrompt() const{
            return prompt;
        }

        const std::vector<std::pair<std::string,std::string>>& getChoices() const {
            return choices;
        }

    private:
        std::string kind;
        std::string prompt;
        std::vector<std::pair<std::string,std::string>> choices;
};





