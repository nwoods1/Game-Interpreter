#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cctype>
#include <iostream>

#include "ExtractConfiguration.h"
#include <deque>

extern "C" { TSLanguage* tree_sitter_socialgaming(); }

//handles integer kind setup entries
void ExtractConfiguration::handleIntegerKind(const ts::Node& setupRule, std::string_view src, Setup::Entry& entry) const {
    // Check for range field
    if (ts::Node rangeNode = setupRule.getChildByFieldName("range"); !rangeNode.isNull()) {
        ts::Node rangeNodeUnwrapped = unwrap_expr(rangeNode);
        if (rangeNodeUnwrapped.getType() == "number_range") {
            entry.range = read_number_range_from(rangeNodeUnwrapped, src);
        }
    }
}
//handles choices kind setup entries
void ExtractConfiguration::handleChoicesKind(const ts::Node& setupRule,
                                             std::string_view src,
                                             Setup::Entry& entry) const
{
    //helper to add key-value pair to choices
    auto push_kv = [&](const std::string& k, const std::string& v) {
        if (!k.empty()) {
            entry.choices.emplace_back(k, v.empty() ? k : v);
        }
    };

    //finds the choices block
    ts::Node choicesBrace = setupRule.getChildByFieldName("choices");
    if (choicesBrace.isNull()) return;
    
    //locates the index of the opening brace
    int braceIndex = -1;
    auto braceRange = choicesBrace.getSourceRange(src);
    for (uint32_t i = 0; i < setupRule.getNumChildren(); ++i) {
        if (setupRule.getChild(i).getSourceRange(src) == braceRange) {
            braceIndex = i;
            break;
        }
    }
    //if no opening brace found, return
    if (braceIndex == -1) return;
    
    //process all named children after the brace until we hit the closing brace
    for (uint32_t i = braceIndex + 1; i < setupRule.getNumChildren(); ++i) {
        ts::Node child = setupRule.getChild(i);
        
        //stop at closing brace
        if (child.getType() == "}") break;
        
        //process enum_description nodes
        if (!child.isNamed()) continue;
        
        if (child.getType() == "enum_description") {
            //extract key and value from enum_description
            std::string text = text_of(child, src);
            //split by colon
            size_t colonPos = text.find(':');
            if (colonPos != std::string::npos) {
                std::string key = trim_quotes(text.substr(0, colonPos));
                std::string val = trim_quotes(text.substr(colonPos + 1));
                //trim whitespace
                ltrim(key); rtrim(key);
                ltrim(val); rtrim(val);
        
                key = trim_quotes(key);
                val = trim_quotes(val);

                push_kv(key, val);
            }
        }
        else if (child.getType() == "ERROR") {
            //in case of parsing errors, try to recover choices from the text
            std::string text = text_of(child, src);

            //split lines and extract key-value pairs
            std::istringstream iss(text);
            std::string line;
            while (std::getline(iss, line)) {
                size_t colonPos = line.find(':');
                if (colonPos != std::string::npos) {
                    std::string key = line.substr(0, colonPos);
                    std::string val = line.substr(colonPos + 1);
                    
                    ltrim(key); rtrim(key);
                    ltrim(val); rtrim(val);
                    
                    key = trim_quotes(key);
                    val = trim_quotes(val);

                    push_kv(key, val);
                }
            }
        }
    }
    
}



//handles default field for setup entries
void ExtractConfiguration::handleDefaultField(const ts::Node& setupRule,
                                              std::string_view src,
                                              Setup::Entry& entry) const {
    //look for default field                                            
    ts::Node defaultNode = setupRule.getChildByFieldName("default");
    if (defaultNode.isNull()) return;
    //unwrap and read default value                                            
    ts::Node v = unwrap_expr(defaultNode);
    if (v.getType() == "quoted_string") {
        entry.defaultRaw = read_quoted_string(v, src);
    } else {
        entry.defaultRaw = trim_quotes(text_of(v, src));
    }
}


//loads file content or uses the provided source string
std::string ExtractConfiguration::loadFile(const std::string& pathOrSource) {
    std::ifstream in(pathOrSource, std::ios::binary);
    std::string source;
    if (in) { std::ostringstream ss; ss << in.rdbuf(); source = ss.str(); }
    else { source = pathOrSource; }

   return source;
}

//parses source string to a syntax tree
ts::Tree ExtractConfiguration::parseToTree(const std::string& source) {
    ts::Language lang = tree_sitter_socialgaming();
    ts::Parser parser(lang);
    ts::Tree tree = parser.parseString(source);
    return tree;
}
//retrieves the configuration node from the syntax tree
ts::Node ExtractConfiguration::getConfigurationNode(const ts::Node& root) {
    ts::Node configNode = root.getChildByFieldName("configuration");
    if (configNode.isNull()) throw std::runtime_error("No configuration section found.");
    return configNode;
}
//reads configuration name
std::string ExtractConfiguration::readConfigName(const ts::Node& configNode, std::string_view src) {
    std::string name;
    if (ts::Node nameNode = configNode.getChildByFieldName("name"); !nameNode.isNull()) {
        ts::Node unwrappedName = unwrap_expr(nameNode);
        name = (unwrappedName.getType() == "quoted_string") ? read_quoted_string(unwrappedName, src) : trim_quotes(text_of(unwrappedName, src));
    }
    return name;
}
//reads player range from configuration
std::pair<int,int> ExtractConfiguration::readPlayerRange(const ts::Node& cfg, std::string_view src) {
    std::pair<int,int> playerRange{0,0};
    if (ts::Node playerRangeNode = cfg.getChildByFieldName("player_range"); !playerRangeNode.isNull()) {
        ts::Node unwrappedRange = unwrap_expr(playerRangeNode);
        if (unwrappedRange.getType() == "number_range") {
            playerRange = read_number_range_from(unwrappedRange, src);
        }
    }
    return playerRange;
}
//reads has_audience field from configuration
bool ExtractConfiguration::readHasAudience(const ts::Node& configNode, std::string_view src) {
    bool hasAudience = false;
    if (ts::Node audienceNode = configNode.getChildByFieldName("has_audience"); !audienceNode.isNull()) {
        ts::Node unwrappedAudience = unwrap_expr(audienceNode);
        hasAudience = to_bool(unwrappedAudience.getSourceRange(src));
    }
    return hasAudience;
}
//extracts setup entries from configuration
Setup ExtractConfiguration::extractSetupEntries(const ts::Node& cfg, std::string_view src) const {
    Setup setup;

    for (auto child : ts::Children{cfg}) {
        if (child.getType() != "setup_rule") continue;

        Setup::Entry entry;
        entry.name = read_setup_entry_name(child, src);
        //read kind field
        if (ts::Node k = child.getChildByFieldName("kind"); !k.isNull()) {
            ts::Node ku = unwrap_expr(k);
            entry.kind = (ku.getType() == "quoted_string") ? read_quoted_string(ku, src) : trim_quotes(text_of(ku, src));
            //handle specific kinds
            if (entry.kind == "integer") {
                this->handleIntegerKind(child, src, entry);
            } 
            else if (entry.kind == "enum" ) {
                this->handleChoicesKind(child, src, entry);
            }
        } else {
            entry.kind.clear();
        }
        //read prompt field
        if (ts::Node promptNode = child.getChildByFieldName("prompt"); !promptNode.isNull()) {
            ts::Node promptUnwrapped = unwrap_expr(promptNode);
            entry.prompt = (promptUnwrapped.getType() == "quoted_string") ? read_quoted_string(promptUnwrapped, src) : trim_quotes(text_of(promptUnwrapped, src));
        } else {
            entry.prompt.clear();
        }
        //read default field
        handleDefaultField(child, src, entry);

        if (!entry.name.empty()) {
            setup.add(std::move(entry));
        }
    }

    return setup;
}
//validates the extracted configuration
void ExtractConfiguration::validateConfiguration(const std::string& name,
                                                 const std::pair<int,int>& playerRange,
                                                 const Setup& setup)
{
    //top-level checks
    if (name.empty())
        throw std::runtime_error("configuration.name is required");

    if (playerRange.first < 0 || playerRange.second < playerRange.first)
        throw std::runtime_error("player_range is invalid: (" + 
                                 std::to_string(playerRange.first) + ", " + 
                                 std::to_string(playerRange.second) + ")");

    //ensure max > 0
    if (playerRange.second == 0)
        throw std::runtime_error("player_range maximum must be greater than 0");
    //ensure at least one setup entry
    auto names = setup.names();
    if (names.empty())
        throw std::runtime_error("At least one setup rule is required");

    //per-entry checks
    for (const auto& n : names) {
        const Setup::Entry& e = setup.get(n);

        if (e.name.empty())
            throw std::runtime_error("setup entry has no name");

        if (e.kind.empty())
            throw std::runtime_error("setup entry '" + e.name + "' has no kind");

        //integer kind checks
        if (e.kind == "integer") {
            if (!e.range.has_value())
                throw std::runtime_error("integer setup '" + e.name + "' must specify a range");
            //validate range values
            const auto [minVal, maxVal] = *e.range;
            if (minVal > maxVal)
                throw std::runtime_error("integer setup '" + e.name + "' has invalid range [" + 
                                         std::to_string(minVal) + ", " + std::to_string(maxVal) + "]");
            //validate default value if present
            if (e.defaultRaw) {
                try {
                    int defVal = to_int(*e.defaultRaw); 
                    if (defVal < minVal || defVal > maxVal)
                        throw std::runtime_error("default " + std::to_string(defVal) + 
                                                 " for '" + e.name + "' out of range [" + 
                                                 std::to_string(minVal) + ", " + std::to_string(maxVal) + "]");
                } catch (const std::invalid_argument&) {
                    throw std::runtime_error("default for '" + e.name + "' is not a valid integer: '" + *e.defaultRaw + "'");
                } catch (const std::out_of_range&) {
                    throw std::runtime_error("default for '" + e.name + "' is out of integer range: '" + *e.defaultRaw + "'");
                }
            }
        }

        //enum kind
        else if (e.kind == "enum") {
            if (e.choices.empty())
                throw std::runtime_error("setup entry '" + e.name + "' has no choices defined");
            //validate default choice if present
            if (e.defaultRaw) {
                bool found = false;
                for (const auto& choice : e.choices) {
                    if (*e.defaultRaw == choice.first || *e.defaultRaw == choice.second) {
                        found = true;
                        break;
                    }
                }
                //default not found in choices
                if (!found) {
                    std::string availableChoices;
                    for (size_t i = 0; i < e.choices.size(); ++i) {
                        if (i > 0) availableChoices += ", ";
                        availableChoices += e.choices[i].first;
                    }
                    throw std::runtime_error("default '" + *e.defaultRaw + "' for '" + e.name + 
                                             "' not found in choices [" + availableChoices + "]");
                }
            }
        }

        //boolean kind
        else if (e.kind == "boolean") {
            if (e.defaultRaw) {
                std::string def = trim_quotes(*e.defaultRaw);
                ltrim(def); rtrim(def);
                if (def != "true" && def != "false")
                    throw std::runtime_error("boolean setup '" + e.name + 
                                             "' must default to true/false, got: '" + *e.defaultRaw + "'");
            }
        }
        //other kinds that need no specific validation
        else if (e.kind == "multiple-choice") { }
        else if (e.kind == "string") { }
        else if (e.kind == "question-answer") { }
        else if (e.kind == "json") { }


        else {
            std::cerr << "Warning: setup entry '" << e.name
                      << "' has unrecognized kind '" << e.kind << "'.\n";
        }
    }
}

//main function to extract configuration from file or source string
Configuration ExtractConfiguration::fromFile(const std::string& pathOrSource) {
  const std::string source = loadFile(pathOrSource);
  const ts::Tree tree = parseToTree(source);
  const ts::Node root = tree.getRootNode();
  const std::string_view src = source;

  const ts::Node configNode = getConfigurationNode(root);

  const std::string name = readConfigName(configNode, src);
  const std::pair<int,int> playerRange = readPlayerRange(configNode, src);
  const bool hasAudience = readHasAudience(configNode, src);
  const Setup setup = extractSetupEntries(configNode, src);

  validateConfiguration(name, playerRange, setup);
  return Configuration(name, playerRange, hasAudience, setup);
}




