#pragma once

#include <vector>
#include <string>

struct Weapon {
    std::string name;
    std::string beats; //perhaps add a vector here instead since one weapon might breat more than one weapon??

    Weapon(const std::string& name, const std::string& beats) : name(name), beats(beats){}
    Weapon() : name(""), beats(""){}
};

class Weapons {
    public: 
        Weapons(std::vector<Weapon> weapons) : weapons_(std::move(weapons)){}
    
        Weapons() : weapons_(std::vector<Weapon>()){}

        const std::vector<Weapon>& getWeapons() const { return weapons_; }
    private:
        std::vector<Weapon> weapons_;
};