#pragma once

#include <string>
#include <vector>

#include "Player.h"
#include "Server.h"

// Class to manage a single game lobby.

// Possible states of a lobby.
enum LobbyState {
    WAITING_FOR_PLAYERS,
    CONFIGURING_GAME,
    VALIDATING,
    READY_TO_START,
    IN_GAME,
    GAME_OVER

};

// Represents a game lobby where players can join, leave, and start games.
// This is where players wait before the game begins.
class Lobby {
  public:
    Lobby(networking::Connection creator);

    // Adds a player to the lobby.
    void addPlayer(const Player &player);

    // Removes a player from the lobby.
    void removePlayer(const Player &player);

    // // TODO: Will implement once game logic is defined
    void startGame();

    // Returns the current state of the lobby.
    LobbyState getState() const;

    // Returns a list of players currently in the lobby.
    std::vector<networking::Connection> getPlayers() const;

    // Checks if the given connection is the lobby creator.
    bool isLobbyCreator(networking::Connection conn) const;

    // Checks if a player name already exists in the lobby.
    bool doesPlayerNameExist(const std::string &name) const;

    std::string setPlayersAndAudienceCount(unsigned int players, bool audience);

    std::deque<networking::Message> &getOutbox();

    void insertInbox(const networking::Message &msg);

    // Processes incoming messages and updates lobby state.
    void update();

    unsigned int getPlayersCount() const;
    unsigned int getAudienceCount() const;

  private:
    LobbyState state;

    networking::Connection lobbyCreator;

    // List of players in the lobby.
    std::vector<networking::Connection> players;
    std::vector<networking::Connection> activePlayers;
    std::vector<networking::Connection> audience;
    std::vector<std::string> playerNames;

    // Message queues for communication
    std::deque<networking::Message> outbox;
    std::deque<networking::Message> inbox;

    unsigned int playerCount;
    unsigned int audienceCount;

    void insertOutbox(const networking::Message &msg);

    void handleInboxMessages();
};