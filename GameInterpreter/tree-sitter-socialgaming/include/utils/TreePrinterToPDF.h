#pragma once
#include <fstream>
#include <string>
#include <iostream>
#include <cpp-tree-sitter.h>


class TreePrinterToPDF {
    public:

        //converts dot to pdf
        static void treeToPDF(const ts::Node& root, const std::string& filename);

    private:
        static void dumpDot(std::ofstream& dotFile, const ts::Node& node, int& i, int parentI = -1);
};