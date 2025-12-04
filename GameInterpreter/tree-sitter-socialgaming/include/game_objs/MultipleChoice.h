#pragma once


#include <string>
#include <utility>
#include <vector>

class MultipleChoice {
    public: 
        MultipleChoice(
            const std::string& kind, 
            const std::string& prompt, 
            const std::vector<std::pair<char,std::string>>& choices) : kind(kind), prompt(prompt), choices(choices){}
    
        MultipleChoice() : kind("multiple-choice"), prompt(""), choices(){}

        
        std::string getKind() const{
            return kind;
        }
        
        std::string getPrompt() const{
            return prompt;
        }


        const std::vector<std::pair<char,std::string>>& getChoices() const {

            return choices;
        }

    private:
        std::string kind;
        std::string prompt;
        std::vector<std::pair<char, std::string>> choices;
};





