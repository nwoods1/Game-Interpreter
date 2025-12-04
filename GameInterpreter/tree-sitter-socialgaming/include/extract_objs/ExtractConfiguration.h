#pragma once
#include <string>
#include "Configuration.h"
#include "astUtils.h"
#include "Setup.h"

class ExtractConfiguration {
public:
    Configuration fromFile(const std::string& pathOrSource); 

private:
    void handleIntegerKind(const ts::Node& setupRule, std::string_view src, Setup::Entry& entry) const;
    void handleChoicesKind(const ts::Node& setupRule, std::string_view src, Setup::Entry& entry) const;
    void handleDefaultField(const ts::Node& setupRule, std::string_view src, Setup::Entry& entry) const;
    std::string loadFile(const std::string& pathOrSource);
    ts::Tree parseToTree(const std::string& source);
    ts::Node getConfigurationNode(const ts::Node& root);
    std::string readConfigName(const ts::Node& cfg, std::string_view src);
    std::pair<int,int> readPlayerRange(const ts::Node& cfg, std::string_view src);
    bool readHasAudience(const ts::Node& cfg, std::string_view src);
    Setup extractSetupEntries(const ts::Node& cfg, std::string_view src) const;
    void validateConfiguration(const std::string& name,
                                                 const std::pair<int,int>& playerRange,
                                                 const Setup& setup);
};
