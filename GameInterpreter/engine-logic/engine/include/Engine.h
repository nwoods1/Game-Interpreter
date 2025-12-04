#pragma once
#include <vector>
#include "GameSpec.h"

class Engine{
public:
    Engine(const GameSpec& spec, const std::vector<Players>& players) 
        : spec_(spec), players_(players) {}

    void loadGame();
    void run();
    void step(); // has to take in some type of rule object
    
    
private:
    const GameSpec& spec_;
    const std::vector<int> players_;
};