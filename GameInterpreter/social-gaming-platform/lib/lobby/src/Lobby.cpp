#include "Lobby.h"

// Default minimum and maximum players for a lobby, to be adjusted once game
// rules are finalized.
static const int DEFAULT_MIN_PLAYERS = 2;
static const int DEFAULT_MAX_PLAYERS = 4;

// Initializes a new lobby in the WAITING_FOR_PLAYERS state.
Lobby::Lobby(networking::Connection creator)
    : state(WAITING_FOR_PLAYERS), lobbyCreator(creator) {}

// Adds a player to the lobby.
void Lobby::addPlayer(const Player &player) {
    players.push_back(player.getConnection());
    playerNames.push_back(player.getName());
}

// Removes a player from the lobby.
void Lobby::removePlayer(const Player &player) {
    auto it =
        std::remove(players.begin(), players.end(), player.getConnection());
    if (it != players.end()) {
        players.erase(it, players.end());
    }
}

LobbyState Lobby::getState() const { return state; }

std::vector<networking::Connection> Lobby::getPlayers() const {
    return players;
}

bool Lobby::doesPlayerNameExist(const std::string &name) const {
    return std::find(playerNames.begin(), playerNames.end(), name) !=
           playerNames.end();
}

// Checks if the given connection is the lobby creator.
bool Lobby::isLobbyCreator(networking::Connection conn) const {
    return lobbyCreator == conn;
}

// Configurator validates that the number of desiredPlayers is within the
// allowed range. Lobby validates that the desired number of players are in the
// lobby, and assigns extras to audience if audience is enabled.
// Returns an error message if validation fails, empty string on success.
std::string Lobby::setPlayersAndAudienceCount(unsigned int desiredPlayers,
                                              bool audienceAllowed) {
    state = VALIDATING;
    unsigned int totalConnections = players.size();
    std::string errorMessage;

    if (desiredPlayers > totalConnections) {
        // Not enough players
        state = WAITING_FOR_PLAYERS;
        errorMessage =
            "Not enough players in the lobby, please wait for more to join.";
        return errorMessage;
    } else if (totalConnections > desiredPlayers && !audienceAllowed) {
        // Too many players and audience not allowed
        state = WAITING_FOR_PLAYERS;
        errorMessage =
            "Too many players in the lobby and audience is not allowed. "
            "Please have some players leave.";
        return errorMessage;
    } else if (totalConnections > desiredPlayers && audienceAllowed) {
        // Assign extras to audience
        unsigned int extras = totalConnections - desiredPlayers;
        audienceCount = extras;
        playerCount = desiredPlayers;

        // assign players and audience: for now just first N are players, rest
        // audience. We can add an option for host to choose later if desired.
        activePlayers.clear();
        audience.clear();
        activePlayers.assign(players.begin(), players.begin() + playerCount);
        audience.assign(players.begin() + playerCount, players.end());

    } else {
        // Exact number of players
        activePlayers.clear();
        audience.clear();

        activePlayers.assign(players.begin(), players.begin() + desiredPlayers);

        playerCount = desiredPlayers;
        audienceCount = 0;
    }
}

unsigned int Lobby::getPlayersCount() const { return playerCount; }

unsigned int Lobby::getAudienceCount() const { return audienceCount; }

std::deque<networking::Message> &Lobby::getOutbox() { return outbox; }

void Lobby::insertInbox(const networking::Message &msg) {
    inbox.push_back(msg);
}

void Lobby::insertOutbox(const networking::Message &msg) {
    outbox.push_back(msg);
}

void Lobby::startGame() {
    // Placeholder for starting the game logic
    // This state will disable lobby interactions and transition to in-game
    // state
    state = IN_GAME;
}

void Lobby::handleInboxMessages() {

    for (const auto &msg : inbox) {
        // Process each message as needed
        // For now, just echo the message back to the outbox

        if (msg.text == "start" && isLobbyCreator(msg.connection)) {
            startGame();
            insertOutbox({msg.connection, "Game is starting!"});
        } else {
            insertOutbox({msg.connection, "Received: " + msg.text});
        }
    }
    inbox.clear();
}

void Lobby::update() { handleInboxMessages(); }
