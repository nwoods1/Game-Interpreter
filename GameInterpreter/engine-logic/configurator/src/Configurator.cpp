#include "Configurator.h"
#include <vector>
#include <string>
#include <algorithm>
#include <charconv>
#include <format>
#include <numeric> 
#include <optional>
#include <string_view>

std::vector<Message> step(std::vector<Message>& in){
    out_.clear();
    in_.clear();
    collectMessages(in);
    
    //No Messages, keep waiting
    if( state_ != ConfigState::Start && in_.empty() ){ return out_; }

    //More than one Message == ambiguity
    if( in_.size() > 1 ){ 
        pushMoreThanOneMessageError();
        return out_;
    }

    switch( state_ ){
        case ConfigState::Start:{
            pushStartMessage();

            //ask and wait for GameSelection
            pushGameSelectionPrompt();
            state_ = ConfigState::GameSelection;
            break;
        }

        case ConfigState::GameSelection:{
            const std::string& msg = peekMessage();
            auto choice = validateGameSelection(msg);

            if(!choice){
                pushGameSelectionError();
                break;
            }

            selected_ = std::move(*choice);
            
            //Ask and wait for Player count
            pushPlayerCountPrompt();
            state_ = ConfigState::PlayerCount;
            break;
        }

        case ConfigState::PlayerCount:{
            const std::string& msg = peekMessage();
            auto count = validatePlayerCount(msg);

            if(!count){
                pushPlayerCountError();
                break;
            }

            //TODO: Add response to VARIABLE block in GameSpec


            //Ask Audience allowed and wait
            pushAudienceAllowedPrompt();
            state_ = ConfigState::Audience;
            break;
        }

        case ConfigState::Audience:{
            const std::string& msg = peekMessage();
            auto audience = validateAudienceAllowed(msg);
            if(!audience.has_value()){
                pushAudienceAllowedError();
                break;
            }

            //TODO: Add response to VARIABLE block in GameSpec


            //LOGIC not finished for the rest of the block
            //Start setup configurations
            buildSetupQueue();
            pushMessage("Customizing Game:");
            pushSetupFieldPrompt();

            state_ = ConfigState::Setup;
            break;
        }

        case ConfigState::Setup:{
            const std::string& msg = peekMessage();
            auto setup = validateSetupField(msg);
            
            if(!setup){
                pushSetupFieldError();
                break;
            }

            // valid setup response -> update in VARIABLES and ask next question

            state_ = ConfigState::Done;
            break;
        }

        case ConfigState::Done: {
            break;
        }
    }

    return out_;
}

// Copys incoming messages to in_ 
void collectMessages(std::vector<Message>& incoming) {
    for (auto& m : incoming) if (m.connection == conn_) in_.push_back(std::move(m));
}

// Adds Message to out_ 
void pushMessage(std::string msg){
    out_.emplace_back(Message(conn_, msg));
}

std::string popMessage(){
    auto msg = std::move(in_.front());
    in_.erase(in_.begin());
    return msg.text;
}

const std::string& peekMessage() const {
    return in_.front().text;
}

void pushMoreThanOneMessageError(){
    pushMessage("Received more than one message, try again");
    switch( state_ ){
        case ConfigState::GameSelection:
            pushGameSelectionPrompt();
            break;
        case ConfigState::PlayerCount:
            pushPlayerCountPrompt();
            break;
        case ConfigState::Audience:
            pushAudienceAllowedPrompt();
            break;
        case ConfigState::Setup:
            //remember setup variable and reask it
            break;
    }
}

void pushStartMessage(){
    pushMessage("=== Game Configurator ===");
}

void pushGameSelectionPrompt() {
    std::string games = std::accumulate(
        std::next(AVAILABLE_GAMES.begin()),
        AVAILABLE_GAMES.end(),
        std::string(AVAILABLE_GAMES.front()),
        [](std::string acc, std::string_view next) {
            acc += ", ";
            acc += next;
            return acc;
        });

    pushMessage("Choose one of the following games:");
    pushMessage(games);
}

std::optional<GameSpec> validateGameSelection(std::string_view msg) {
    auto it = std::find(AVAILABLE_GAMES.begin(), AVAILABLE_GAMES.end(), msg);

    if (it != AVAILABLE_GAMES.end()) {
        return GameSpec{std::string(*it)}; //depending on what our logic will be
    }

    // not found
    return std::nullopt;
}

void pushGameSelectionError(){
    pushMessage("Invalid entry, try again.");
    pushGameSelectionPrompt();
}

void pushPlayerCountPrompt() {
    const std::string& name = selected_.configuration.getName();
    auto [min, max] = selected_.configuration.get_player_range();

    pushMessage(std::format("{} allows between {} and {} players.", name, min, max));
    pushMessage("How many players will play?");
}

std::optional<int> validatePlayerCount(std::string_view msg) {
    int count = 0;
    const char* begin = msg.data();
    const char* end   = msg.data() + msg.size();

    auto [ptr, ec] = std::from_chars(begin, end, count);

    if (ec != std::errc{} || ptr != end)
        return std::nullopt;

    auto [minPlayers, maxPlayers] = selected_.configuration.get_player_range();
    if (count < minPlayers || count > maxPlayers)
        return std::nullopt;

    return count;
}

void pushPlayerCountError(){
    pushMessage("Invalid entry, try again.");
    pushPlayerCountPrompt();
}

void pushAudienceAllowedPrompt(){
    pushMessage("Are spectators allowed? (true/false)");
}

std::optional<bool> validateAudienceAllowed(std::string_view msg){
    if(msg == "true"){
        return true;
    }
    if(msg == "false"){
        return false;
    }

    return std::nullopt;
}


void pushAudienceAllowedError(){
    pushMessage("Invalid entry, try again.");
    pushAudienceAllowedPrompt();
}



void buildSetupQueue(){
    //still figuring out how to retrieve setup fields
    //setupfields.emplace_back("SETUP FIELDS"); 
}

std::optional<SetUpFields> popSetupField() {
    /* if (setupFields_.empty()) return std::nullopt;

    auto curr = setupFields_.front();  
    setupFields_.erase(setupFields_.begin());
    return curr; */

    return std::nullopt;
}

void pushSetupFieldPrompt(){
    /* if(setupFields.empty()){
        return;
    }
    pushMessage(getSetupFieldPrompt(setupFields.begin())); */
}

std::string getSetupFieldPrompt(SetUpFields setup){
    switch (setup){
        case SetUpFields::Rounds:
            return selected_.configuration().getRounds().getPrompt();
            break;
        case SetUpFields::Voting:
            return selected_.configuration().getVoting().getPrompt();
            break;
        case SetUpFields::MultipleChoice:
            return selected_.configuration().getMultipleChoice().getPrompt();
            break;
        case SetUpFields::Mode:
            return selected_.configuration().getMode().getPrompt();
            break;
        case SetUpFields::QuestionAnswer:
            return selected_.configuration().getQuestionAnswer().getPrompt();
            break;
    }
    return "";
}

std::optional<std::string> validateSetupField(const std::string& msg){
    return std::nullopt;
}

void pushSetupFieldError(){
    pushMessage("Invalid entry, try again.");
    pushSetupFieldPrompt();
}

