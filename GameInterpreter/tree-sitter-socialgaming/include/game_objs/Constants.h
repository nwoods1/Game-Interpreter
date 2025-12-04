#pragma once
#include "Weapons.h"
#include "ValueMap.h"
#include <map>

class Constants {
    public: 

        const std::map<std::string, ValueMap>& getConstants() const {
            return constants;
        }

        void addConstant(const std::string& nameOfConstant, const ValueMap& valueMap){
            constants[nameOfConstant] = valueMap;
        }

    private:
        std::map<std::string, ValueMap> constants;
};


