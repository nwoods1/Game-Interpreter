#pragma once

#include <string>
#include <utility>
#include "Setup.h"

class Configuration {
    public: 
        Configuration(
            std::string name, 
            std::pair<int, int> player_range,
            bool audience,
            Setup setup
        ) : name_(std::move(name)), player_range_(player_range), audience_(audience), setup_(std::move(setup)){}

        
        Configuration() : name_(std::string("")), player_range_({0,0}), audience_(false), setup_(Setup()){}
        
        const std::string& getName() const { return name_; }

        const std::pair<int,int>& get_player_range() const { return player_range_; }

        bool hasAudience() const{ return audience_; }

        const Setup& getSetup() const { return setup_; }

    private:
        std::string name_;
        std::pair<int, int> player_range_;
        bool audience_;
        Setup setup_;
};