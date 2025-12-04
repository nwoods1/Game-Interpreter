#include "LobbyManager.h"

#include <iostream>
#include <sstream>

LobbyManager::LobbyManager(Messenger &messenger) : messenger(messenger) {}

// Generates a unique game code.
std::string LobbyManager::generateGameCode() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(1000, 9999);

    std::string code;
    do {
        code = std::to_string(dis(gen));
    } while (lobbies.find(code) != lobbies.end());

    return code;
}

// Creates a new lobby and returns its game code.
std::string LobbyManager::createLobby(Player &player) {
    std::string gameCode = generateGameCode();
    lobbies.emplace(gameCode, Lobby(player.getConnection()));
    return gameCode;
}

// Player joins an existing lobby using the game code.
std::string LobbyManager::joinLobby(const std::string &gameCode,
                                    Player player) {
    auto it = lobbies.find(gameCode);
    if (it != lobbies.end()) {

        it->second.addPlayer(player);
        return "Joined lobby with game code: " + gameCode;
    }
    return "Lobby with game code " + gameCode + " does not exist.";
}

Player *LobbyManager::getPlayerByConnection(networking::Connection conn) {
    auto it = players.find(conn);
    if (it != players.end()) {
        return &it->second;
    }
    return nullptr;
}

Lobby *LobbyManager::getLobby(const std::string &gameCode) {
    auto lobby = lobbies.find(gameCode);
    if (lobby != lobbies.end()) {
        return &lobby->second;
    }
    return nullptr;
}

// Send message to everyone. Not useful yet.
void LobbyManager::queueMessageGlobal(networking::Connection conn,
                                      const std::string &message) {
    for (auto &[connMapping, player] : players) {
        auto client = player.getConnection();
        outbox.push_back({client, message});
    }
}

// Send message to all in lobby
void LobbyManager::queueMessage(networking::Connection conn,
                                const std::string &message) {
    Player *sender = getPlayerByConnection(conn);
    if (!sender) {
        return;
    }
    std::string lobbyCode = sender->getCurrentLobbyCode();
    auto foundLobby = lobbies.find(lobbyCode);
    if (foundLobby == lobbies.end()) {
        return;
    }
    Lobby &currentLobby = foundLobby->second;

    // Iterate over players in the lobby
    for (const auto &playerInLobby : currentLobby.getPlayers()) {
        // Check if the current player is NOT the sender
        if (playerInLobby.id != sender->getConnection().id) {
            std::cout << "Queueing broadcast message to player connection "
                      << playerInLobby.id << "\n";
            outbox.push_back({playerInLobby, message});
        }
    }
}

// Send message to only the messaging client. Can be used for help/errors
void LobbyManager::queueMessageSelf(networking::Connection conn,
                                    const std::string &message) {
    outbox.push_back({conn, message});
}

void LobbyManager::sendQueuedMessages() {

    // First, collect messages from all lobbies
    collectLobbyMessages();

    if (!outbox.empty()) {
        messenger.send(outbox);
        outbox.clear();
    }
}

void LobbyManager::handlePlayerMessage(networking::Connection conn,
                                       const std::string &message,
                                       std::string *username) {
    Player *player = getPlayerByConnection(conn);
    if (!player) {
        // THIS SHOULD NOT HAPPEN
        std::cout << "Error: Received message from unknown connection "
                  << conn.id << "\n";
        return;
    }

    std::cout << "Player " << player->getConnection().id
              << " (State: " << player->getState() << "): " << message << "\n";

    switch (player->getState()) {
    case WAITING_FOR_INITIAL_SETUP:
        if (message == "create") {

            player->setState(WAITING_FOR_PRIVATE_OR_PUBLIC);
            queueMessageSelf(
                conn,
                "Creating a new lobby. Do you want it to be public or "
                "private?\n Public lobbies will be available for anyone to "
                "join.\n Private lobbies will require you to share the "
                "game code\n\n (Type 'public' or 'private')");

            // queueMessageSelf(conn, "Please enter your name:");

        } else if (message.rfind("join ", 0) == 0) {
            if (message.length() <= 5) {
                queueMessageSelf(
                    conn, "Please specify a lobby code. Usage: join <code>");
                return;
            }
            std::string gameCode = message.substr(5);
            gameCode.erase(0, gameCode.find_first_not_of(" \t"));
            gameCode.erase(gameCode.find_last_not_of(" \t") + 1);

            // Check if lobby exists before asking for a name
            if (lobbies.find(gameCode) == lobbies.end()) {
                queueMessageSelf(conn, "Lobby with game code " + gameCode +
                                           " does not exist.");
                return;
            }

            // Lobby exists, now ask for name.
            player->setCurrentLobbyCode(gameCode);
            player->setState(WAITING_FOR_NAME);
            queueMessageSelf(conn, "Lobby found. Please enter your name:");

        } else if (message == "list") {
            if (publicLobbies.empty()) {
                queueMessageSelf(conn, "No active public lobbies.");
            } else {
                std::string lobbyList = "Active public lobbies:\n";
                for (const auto &[code, lobby] : publicLobbies) {
                    lobbyList += "- " + code + "\n";
                }
                queueMessageSelf(conn, lobbyList);
            }
        } else {
            queueMessageSelf(conn,
                             "Invalid command. Use 'create', 'join <code>', or "
                             "'list'.");
        }
        break;

    case WAITING_FOR_NAME: {
        std::string desiredName = message;
        if (desiredName.empty() || desiredName.length() > 20) {
            queueMessageSelf(conn, "Invalid name. Must be 1-20 characters.");
            return;
        }

        Lobby *lobby = getLobby(player->getCurrentLobbyCode());
        if (!lobby) {
            queueMessageSelf(conn, "Lobby not found. Please try again.");
            player->setState(WAITING_FOR_INITIAL_SETUP);
            return;
        }

        // Check if name already exists in the lobby
        if (lobby->doesPlayerNameExist(desiredName)) {
            queueMessageSelf(
                conn,
                "Name already taken in this lobby. Please choose another:");
            return;
        }

        // Name is valid, now officially join the lobby
        player->setName(desiredName);
        std::string joinResult =
            joinLobby(player->getCurrentLobbyCode(), *player);

        player->setState(IN_LOBBY);
        queueMessageSelf(
            conn, "Welcome, " + desiredName + "! You have joined lobby " +
                      player->getCurrentLobbyCode() + "." + "\n" +
                      " You can now chat with other players in the lobby while "
                      "waiting for the game to start.");

        // Notify others in the lobby
        queueMessage(conn, desiredName + " has joined the lobby!");
        break;
    }

    case IN_LOBBY: {
        // Handle chat messages from players already in a lobby
        std::string playerName = player->getName();
        if (playerName.empty()) {
            playerName = "Player " + std::to_string(player->getConnection().id);
        }
        queueMessage(conn, playerName + "> " + message);
        queueMessageSelf(conn, "You> " + message);
        break;
    }
    case WAITING_FOR_PRIVATE_OR_PUBLIC:
        if (message == "public" || message == "private") {
            bool isPublic = (message == "public");
            std::string gameCode = createLobby(*player);
            auto it = lobbies.find(gameCode);
            if (isPublic && it != lobbies.end()) {
                publicLobbies.emplace(gameCode, it->second);
            }

            player->setCurrentLobbyCode(gameCode);
            player->setState(WAITING_FOR_NAME);
            queueMessageSelf(conn,
                             messenger.generateLobbyCreatedMessage(gameCode) +
                                 "\nPlease enter your name:");
        } else {
            queueMessageSelf(
                conn, "Invalid choice. Please type 'public' or 'private'.");
        }
        break;
    default:
        queueMessageSelf(conn, "You are in an unhandled state.");
        break;
    }
}

// Sends a welcome message to the new player
// TODO: Request and set player name, then ask them to create/join a lobby
void LobbyManager::handleNewPlayer(Player player) {
    networking::Connection conn = player.getConnection();

    // Store the player (moved into the map)
    auto [it, inserted] = players.emplace(conn, std::move(player));

    if (inserted) {
        // Use the player from the map, not the moved-from parameter
        queueMessageSelf(conn, messenger.generateWelcomeMessage());
    }
}

void LobbyManager::handleLobbyValidationMessage(networking::Connection conn,
                                                const std::string &message) {
    return;
}

void LobbyManager::collectLobbyMessages() {
    for (auto &[code, lobby] : lobbies) {
        auto &lobbyOutbox = lobby.getOutbox();
        outbox.insert(outbox.end(), lobbyOutbox.begin(), lobbyOutbox.end());
        lobbyOutbox.clear();
    }
}
