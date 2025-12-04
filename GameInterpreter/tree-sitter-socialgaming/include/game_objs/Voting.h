#pragma once

#include <string>

class Voting {
    public: 
        Voting(
            const std::string& kind, 
            const std::string& prompt) : kind(kind), prompt(prompt){} 
    
        Voting() : kind("boolean"), prompt(""){}

        
        std::string getKind() const{
            return kind;
        }
        
        std::string getPrompt() const{
            return prompt;
        }

    private:
        std::string kind;
        std::string prompt;
};





