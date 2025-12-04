#pragma once

#include <sstream>

#include "Player.h"
#include "Server.h"

class Messenger {
  public:
    Messenger(networking::Server &server);
    void sendToPlayer(const Player &player, const std::string &message);
    void broadcast(const std::string &message,
                   const std::vector<Player> &players);
    void sendWelcomeMessage(const Player &player);
    std::string generateWelcomeMessage();
    std::string generateLobbyCreatedMessage(const std::string &gameCode);
    void send(std::deque<networking::Message> messages);

  private:
    networking::Server &server;
};
