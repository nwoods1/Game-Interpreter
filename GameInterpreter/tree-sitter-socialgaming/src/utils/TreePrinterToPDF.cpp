#include "TreePrinterToPDF.h"

    void TreePrinterToPDF::treeToPDF(const ts::Node& root, const std::string& filename){
        std::ofstream dotFile(filename + ".dot");
        //dot syntax
        dotFile << "digraph AST {\n";
        dotFile << "  node [shape=box, style=rounded];\n";

        int i = 0; //node index

        //go through all nodes in tree
        dumpDot(dotFile, root, i);

        dotFile << "}\n";
        dotFile.close();
        
        //create pdf from dot
        std::system(("dot -Tpdf " + filename + ".dot -o " + filename + ".pdf").c_str());
        
        std::cout << "\n\n" + filename + ".pdf created, check the build folder.\n\n";
    }


    void TreePrinterToPDF::dumpDot(std::ofstream& dotFile, const ts::Node& node, int& i, int parentI) {
        

        int cur = i++;

        std::string nodeType(node.getType());
        
        
        dotFile << "  node" << cur << " [label=\"" << nodeType << "\"];\n";

        //connect parent to current node
        if(parentI != -1){
            dotFile << "  node" << parentI << " -> node" << cur << ";\n";
        }

        //traverse all children
        for (uint32_t index = 0; index < node.getNumNamedChildren(); index++){
            dumpDot(dotFile, node.getNamedChild(index), i, cur);
        }
    }