#include "Messenger.h"

Messenger::Messenger(networking::Server &server) : server(server) {}

void Messenger::sendToPlayer(const Player &player, const std::string &message) {
    server.send({{player.getConnection(), message}});
}

void Messenger::broadcast(const std::string &message,
                          const std::vector<Player> &players) {
    for (const auto &player : players) {
        sendToPlayer(player, message);
    }
}

void Messenger::sendWelcomeMessage(const Player &player) {
    std::string welcomeMessage = generateWelcomeMessage();
    sendToPlayer(player, welcomeMessage);
}

std::string Messenger::generateWelcomeMessage() {
    std::ostringstream oss;
    oss << "Welcome to The Social Gaming Platform!\n\n";
    oss << "Getting started:\n";
    oss << "• Type 'create' to start a new game lobby\n";
    oss << "• Type 'join <code>' to join an existing lobby\n";
    oss << "• Type 'list' to see available lobbies\n\n";
    oss << "What would you like to do?\n";
    return oss.str();
}

std::string
Messenger::generateLobbyCreatedMessage(const std::string &gameCode) {
    std::ostringstream oss;
    oss << "Lobby created! Your game code is: " << gameCode << "\n";
    oss << "Share this code with friends so they can join your lobby.\n";
    oss << "Waiting for players to join...\n";
    return oss.str();
}

void Messenger::send(std::deque<networking::Message> messages) {
    server.send(messages);
}
