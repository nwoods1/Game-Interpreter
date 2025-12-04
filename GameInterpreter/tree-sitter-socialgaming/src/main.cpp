#include <cpp-tree-sitter.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include "extract_objs/ExtractConfiguration.h"
#include "extract_objs/ExtractConstants.h"
#include "extract_objs/ExtractRules.h"
#include "utils/TreePrinterToPDF.h"
#include <filesystem>

extern "C" {
TSLanguage* tree_sitter_socialgaming();
}



int main(int argc, char** argv) {
    
    const char* path = (argc > 1)
        ? argv[1] : "../games/rock-paper-scissors.game"; 

    std::ifstream f(path);
    
    if(!f.is_open()){
        throw std::runtime_error(std::string("Your current working directory is: " + std::filesystem::current_path().string() 
        + "\nGame file not found in path: ") + path);
    }

    try {
        ExtractConfiguration extractor;
        Configuration config = extractor.fromFile(path);

        std::cout << "Extracted Configuration:\n";
        std::cout << "Game name: " << config.getName() << "\n";
        std::cout << "Player range: (" << config.get_player_range().first
                  << ", " << config.get_player_range().second << ")\n";
        std::cout << "Has audience: " << std::boolalpha << config.hasAudience() << "\n\n";

        const Setup& setup = config.getSetup();

        std::cout << "Setup entries found:\n";
        for (const auto& name : setup.names()) {
            std::cout << "• " << name << "\n";
            std::cout << "    kind: " << setup.kindOf(name) << "\n";
            std::cout << "    prompt: \"" << setup.promptOf(name) << "\"\n";

            if (auto range = setup.rangeOf(name)) {
                std::cout << "    range: (" << range->first << ", " << range->second << ")\n";
            }
            const auto& chs = setup.choicesOf(name);
            if (!chs.empty()) {
                std::cout << "    choices:\n";
                for (auto& [k, lbl] : chs) {
                    std::cout << "        " << k << " -> \"" << lbl << "\"\n";
                }
            }
            if (auto d = setup.defaultOf(name)) {
                std::cout << "    default: " << *d << "\n";
            }

            std::cout << "\n";
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }


    //please dont remove my code
    try {
        ExtractConstants extractorForConstants;
        Constants constants = extractorForConstants.fromFileConstants(path);

        std::cout << "Attempting to extract Constants...\n\n";

        for(const auto& [nameOfConstant, valueMap] : constants.getConstants()) {

            std::cout <<"Name of Constant: " << nameOfConstant << "\n\n"; //should be weapons

            auto& fields = valueMap.get_map_entries();

            for(size_t i = 0; i + 1 < fields.size(); i += 2){
                auto& [firstKey, firstValue] = fields.at(std::to_string(i));
                auto& [secondKey, secondValue] = fields.at(std::to_string(i + 1));

                std:: cout << " " << firstKey << ": "<<  firstValue << ", " << secondKey << ": " << secondValue << std::endl;
            }
            
            // for(const auto& [valueMapIndex, expression] : valueMap.get_map_entries()) {
            //     std::cout << "Field " << valueMapIndex << ": {"<<   expression.kind << ": " << expression.value << "}\n";
            // }
        }


        std::cout << "\nDone extracting Constants.\n";
    }
     catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

        try {
        // Reset file stream to beginning
        f.clear();                         
        f.seekg(0, std::ios::beg);        

        std::stringstream buffer;
        buffer << f.rdbuf();
        std::string source = buffer.str();

        std::cout << "\nAttempting to parse rules from source...\n";
        auto rulesProgram = social_gaming::rules::parseRulesFromSource(source);

        std::cout << "\nParsed rules successfully.\n";
        std::cout << "Top-level rule statements: " << rulesProgram.body.size() << "\n";

    } catch (const std::exception& e) {
        std::cerr << "Error while parsing rules: " << e.what() << "\n";
        return 1;
    }


    return 0;
}



