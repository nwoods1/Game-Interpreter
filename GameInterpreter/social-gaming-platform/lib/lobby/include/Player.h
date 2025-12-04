#pragma once
#include <string>
#include <vector>

#include "Server.h"

enum PlayerState {
    WAITING_FOR_INITIAL_SETUP,
    WAITING_FOR_PRIVATE_OR_PUBLIC,
    WAITING_FOR_NAME,
    IN_LOBBY,
};

// Class to represent a player in the system. Stores player name and connection.
class Player {
  private:
    std::string name;
    networking::Connection connection;
    PlayerState state;
    std::string currentLobbyCode;
    bool isHost;
    bool isActivePlayer;

  public:
    Player(const std::string &playerName, networking::Connection conn);
    Player(networking::Connection conn) : connection(conn) {
        state = WAITING_FOR_INITIAL_SETUP;
    }

    std::string getName() const;
    networking::Connection getConnection() const;
    void setName(const std::string &newName);
    void setState(PlayerState newState);
    PlayerState getState() const;
    void setCurrentLobbyCode(const std::string &lobbyCode);
    std::string getCurrentLobbyCode() const;
    void setIsHost(bool host);
    bool getIsHost() const;
    void setIsActivePlayer(bool active);
    bool getIsActivePlayer() const;
};
