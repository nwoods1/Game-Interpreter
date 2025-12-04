#pragma once
#include <memory>
#include <string_view>

#include "GameSpec.h"

struct Message {
    Connection connection;
    std::string text;
}

class Player {
    std::string getName() const;
    networking::Connection getConnection() const;
}

enum class ConfigState {
    Start,
    GameSelection,
    PlayerCount,
    Audience,
    Setup,
    Done
};

enum class AvailableGames { RPS, Trivia };
inline constexpr std::vector<std::string_view> AVAILABLE_GAMES = {"RPS",
                                                                  "Trivia"};

enum class SetUpFields { Rounds, Voting, MultipleChoice, Mode, QuestionAnswer };
enum class Kind {
    Boolean,
    Integer,
    String,
    Enum,
    MultipleChoice,
    QuestionAnswer,
    Json
};

class Configurator {
  public:
    explicit Configurator(const Player &host)
        : host_(host), conn_(host.getConnection), state_(ConfigState::Start) {}
    std::vector<Message> step(std::vector<Message> &in);

  private:
    const Player &host_;
    Connection conn_;
    ConfigState state_;
    std::vector<Message> out_;
    std::vector<Message> in_;
    GameSpec selected_;
};