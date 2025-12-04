


#include "Setup.h"
#pragma once

#include <string>
#include <utility>

class Rounds {
    public: 
        Rounds(
            const std::string& kind, 
            const std::string& prompt, 
            const std::pair<int,int>& range
            ) : kind_(std::move(kind)), prompt_(std::move(prompt)), range_(std::move(range)) {}
    
        Rounds() : kind_(std::string("")), prompt_(std::string("")), range_({0,0}) {}
        
        const std::string& getKind() const { return kind_; }
        
        const std::string& getPrompt() const { return prompt_; }

        const std::pair<int,int>& getRange() const { return range_; }


    private:
        std::string kind_;
        std::string prompt_;
        std::pair<int,int> range_;
};





