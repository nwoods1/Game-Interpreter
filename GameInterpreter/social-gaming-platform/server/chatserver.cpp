/////////////////////////////////////////////////////////////////////////////
//                         Single Threaded Networking
//
// This file is distributed under the MIT License. See the LICENSE file
// for details.
/////////////////////////////////////////////////////////////////////////////

#include <unistd.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "LobbyManager.h"
#include "Server.h"

using networking::Connection;
using networking::Message;
using networking::Server;

std::vector<Connection> clients;
std::unordered_map<int, std::string> usernames; // Username storage
std::unique_ptr<LobbyManager> lobbyManager;

void onConnect(Connection c) {
    std::cout << "New connection found: " << c.id << "\n";
    clients.push_back(c);

    // Handle new player connection, for now it just prints welcome message
    Player player(c);
    if (lobbyManager) {
        lobbyManager->handleNewPlayer(std::move(player));
    }

    // Default username to connection id
    usernames[c.id] = std::to_string(c.id);
}

void onDisconnect(Connection c) {
    std::cout << "Connection lost: " << c.id << "\n";
    auto eraseBegin = std::remove(std::begin(clients), std::end(clients), c);
    clients.erase(eraseBegin, std::end(clients));
    usernames.erase(c.id);

    if (lobbyManager) {
        Player *player = lobbyManager->getPlayerByConnection(c);
        if (player) {
            std::string lobbyCode = player->getCurrentLobbyCode();
            if (!lobbyCode.empty()) {
                Lobby *lobby = lobbyManager->getLobby(lobbyCode);
                if (lobby) {
                    lobby->removePlayer(*player);
                }
            }
        }
    }
}

struct MessageResult {
    std::string result;
    bool shouldShutdown;
    bool whisper;
    uintptr_t recipientID;
};

MessageResult processMessages(Server &server,
                              const std::deque<Message> &incoming) {
    std::ostringstream result;
    bool quit = false;
    // bool selfFlag = false; // Local indicator if message should only be shown
    // to sender.
    uintptr_t recipientID = 0; // Local storing client ID of sender
    for (const auto &message : incoming) {
        if (message.text == "/quit") {
            server.disconnect(message.connection);
        } else if (message.text == "/shutdown") {
            std::cout << "Shutting down.\n";
            quit = true;

            // Username test command
        } else if (message.text.rfind("/nickname ", 0) == 0) {
            std::string name = message.text.substr(10);
            usernames[message.connection.id] = name;
            result << "User " << message.connection.id << " renamed to " << name
                   << "\n";

            // Hidden message test (client sending message to self)
        } else if (message.text.rfind("/tell ", 0) == 0) {
            std::string name = message.text.substr(6);
            result << usernames[message.connection.id] << "> (Hidden) "
                   << message.text << "\n";
            // selfFlag = true; // If invalid command, limit message to sender.
            recipientID = message.connection.id;

        } else if (message.text.rfind("/", 0) == 0) {
            result << "[SERVER] " << message.connection.id
                   << " sent invalid command "
                   << "\n";
        } else {
            result << usernames[message.connection.id] << "> " << message.text
                   << "\n";
        }
    }
    return MessageResult{result.str(), quit};
}

std::deque<Message> buildOutgoing(const std::string &log) {
    std::deque<Message> outgoing;
    for (auto client : clients) {
        outgoing.push_back({client, log});
    }
    return outgoing;
}

// Requested, function for sending
std::deque<Message> buildOutgoingQuiet(const std::string &log,
                                       uintptr_t targetClient) {
    std::deque<Message> outgoing;
    auto client = std::find_if(
        clients.begin(), clients.end(), // specify client(s)
        [targetClient](const Connection &c) { return c.id == targetClient; });
    if (client != clients.end()) {
        outgoing.push_back({*client, log}); // send only to target client
    }
    return outgoing;
}

std::string getHTTPMessage(const char *htmlLocation) {
    if (access(htmlLocation, R_OK) != -1) {
        std::ifstream infile{htmlLocation};
        return std::string{std::istreambuf_iterator<char>(infile),
                           std::istreambuf_iterator<char>()};
    }

    // The following code is commented out as it is causing issues with building
    // and is not currently needed.
    // // whisperFlag and targetID only used for non-global messages
    // const auto [log, shouldQuit, whisperFlag, targetID] =
    //     processMessages(server, filtered);

    // if (!log.empty()) {
    //   if (whisperFlag) { // General usage for non-global messaging
    //     const auto broadcast = buildOutgoingQuiet(log, targetID);
    //     for (const auto &msg : broadcast)
    //       outbox.push_back(msg);
    //   }
    //   else { // Usual global messaging
    //     const auto broadcast = buildOutgoing(log);
    //     for (const auto &msg : broadcast)
    //       outbox.push_back(msg);
    //   }
    // }

    std::cerr << "Unable to open HTML index file:\n" << htmlLocation << "\n";
    std::exit(-1);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "Usage:\n  " << argv[0] << " <port> <html response>\n"
                  << "  e.g. " << argv[0] << " 4002 ./webchat.html\n";
        return 1;
    }

    const unsigned short port = std::stoi(argv[1]);
    Server server{port, getHTTPMessage(argv[2]), onConnect, onDisconnect};
    Messenger messenger(server);

    lobbyManager = std::make_unique<LobbyManager>(messenger);

    while (true) {
        bool errorWhileUpdating = false;
        try {
            server.update();
        } catch (std::exception &e) {
            std::cerr << "Exception from Server update:\n"
                      << " " << e.what() << "\n\n";
            errorWhileUpdating = true;
        }

        const auto incoming = server.receive();
        auto trim = [](const std::string &s) {
            auto b = s.find_first_not_of(" \r\n\t");
            if (b == std::string::npos)
                return std::string{};
            auto e = s.find_last_not_of(" \r\n\t");
            return s.substr(b, e - b + 1);
        };

        std::deque<networking::Message> outbox;

        auto sendOne = [&](networking::Connection c, std::string_view txt) {
            outbox.push_back({c, std::string(txt)});
        };

        std::deque<networking::Message> filtered;
        filtered.clear();
        for (const auto &m : incoming) {
            const auto text = trim(m.text);
            if (text.empty()) {
                sendOne(
                    m.connection,
                    R"({"t":"error","code":"EmptyMessage","detail":"Message cannot be empty."})");
                continue;
            }
            filtered.push_back({m.connection, text});
        }

        // const auto [log, shouldQuit] = processMessages(server, filtered);

        // Handle player messages through LobbyManager
        for (const auto &msg : filtered) {
            if (lobbyManager) {
                // Debug print remove later
                std::cout << "Handling message from connection "
                          << msg.connection.id << ": " << msg.text << "\n";
                lobbyManager->handlePlayerMessage(
                    msg.connection, msg.text, &usernames[msg.connection.id]);
            }
        }

        // if (!log.empty()) {
        //     const auto broadcast = buildOutgoing(log);
        //     for (const auto &msg : broadcast)
        //         outbox.push_back(msg);
        // }

        if (!outbox.empty()) {
            server.send(outbox);
        }

        lobbyManager->sendQueuedMessages();

        // if (shouldQuit || errorWhileUpdating) {
        //     break;
        // }

        sleep(1);
    }

    return 0;
}
