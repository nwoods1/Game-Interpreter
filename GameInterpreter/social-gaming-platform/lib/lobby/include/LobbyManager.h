#pragma once
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "Lobby.h"
#include "Messenger.h"

// Class to manage multiple lobbies and player interactions.

class LobbyManager {
  public:
    LobbyManager(Messenger &messenger);

    // Generates a unique game code.
    std::string generateGameCode();

    // Handles a new player connection: for now, just sends a welcome message
    void handleNewPlayer(Player player);

    // Creates a new lobby and returns its game code.
    std::string createLobby(Player &player);

    // Player joins an existing lobby using the game code.
    std::string joinLobby(const std::string &gameCode, Player player);

    // Player leaves current lobby and returns to main lobby.
    std::string leaveLobby(const std::string &gameCode);

    // TODO
    // std::string processLobbyMessage(const std::string &gameCode,
    //                                 const std::string &message);

    // Starts a new lobby or joins an existing one based on player input.
    std::string startOrJoinLobby(Player player, const std::string &input);

    Lobby *getLobby(const std::string &gameCode);
    void removeLobby(const std::string &gameCode);

    // TODO: Main loop to run all lobbies.
    // void runLobbies();

    Player *getPlayerByConnection(networking::Connection conn);

    void queueMessageGlobal(networking::Connection conn,
                            const std::string &message);

    void queueMessageSelf(networking::Connection conn,
                          const std::string &message);

    void queueMessage(networking::Connection conn, const std::string &message);

    void handlePlayerMessage(networking::Connection conn,
                             const std::string &message, std::string *username);

    void handleLobbyValidationMessage(networking::Connection conn,
                                      const std::string &message);

    void sendQueuedMessages();

  private:
    Messenger &messenger;

    // Maps game codes to their respective lobbies.
    std::unordered_map<std::string, Lobby> lobbies;

    // Maps public lobby codes to their respective lobbies.
    // Used to list available public lobbies.
    std::unordered_map<std::string, Lobby> publicLobbies;

    std::unordered_map<networking::Connection, Player,
                       networking::ConnectionHash>
        players;

    // Outgoing message queue to be sent by the main server loop.
    std::deque<networking::Message> outbox;

    void collectLobbyMessages();
};