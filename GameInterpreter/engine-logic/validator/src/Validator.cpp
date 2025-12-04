#include "Validator.h"
#include "GameSpec.h"


std::string Validator::validate(){
    if(!spec_) {
        return "Invalid GameSpec!";
    }


    return "OK";
}