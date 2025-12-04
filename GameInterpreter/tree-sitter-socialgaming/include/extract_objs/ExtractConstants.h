#pragma once
#include <string>
#include "Constants.h"
#include "astUtils.h"

class ExtractConstants {
public:
    Constants fromFileConstants(const std::string& path) const;
};
