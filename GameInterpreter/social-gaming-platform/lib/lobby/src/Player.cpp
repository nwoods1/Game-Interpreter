#include "Player.h"

Player::Player(const std::string &playerName, networking::Connection conn)
    : name(playerName), connection(conn) {
    state = WAITING_FOR_INITIAL_SETUP;
}

std::string Player::getName() const { return name; }
networking::Connection Player::getConnection() const { return connection; }
void Player::setName(const std::string &newName) { name = newName; }
void Player::setState(PlayerState newState) { state = newState; }
PlayerState Player::getState() const { return state; }
void Player::setCurrentLobbyCode(const std::string &lobbyCode) {
    currentLobbyCode = lobbyCode;
}
std::string Player::getCurrentLobbyCode() const { return currentLobbyCode; }

void Player::setIsHost(bool host) { isHost = host; }
bool Player::getIsHost() const { return isHost; }
void Player::setIsActivePlayer(bool active) { isActivePlayer = active; }
bool Player::getIsActivePlayer() const { return isActivePlayer; }
