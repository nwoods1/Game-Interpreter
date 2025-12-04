#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include <algorithm>
#include <deque>
#include <string>
#include <unordered_set>
#include <cstdint>

#include "Lobby.h"
#include "LobbyManager.h"
#include "Messenger.h"
#include "Player.h"
#include "Server.h"

class DummyServer : public networking::Server {
public:
    DummyServer()
        : networking::Server(
              0,
              std::string{},
              [](networking::Connection) {},
              [](networking::Connection) {}
          ) {}
};

static bool is_all_digits(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](unsigned char c){ return std::isdigit(c); });
}

TEST_CASE("generateGameCode() produces 4-digit numeric strings") {
    DummyServer server;
    Messenger messenger(server);
    LobbyManager manager(messenger);

    for (int i = 0; i < 50; ++i) {
        std::string code = manager.generateGameCode();
        CHECK(code.size() == 4);
        CHECK(is_all_digits(code));
    }
}

TEST_CASE("createLobby() returns unique codes across many lobbies") {
    DummyServer server;
    Messenger messenger(server);
    LobbyManager manager(messenger);

    std::unordered_set<std::string> seen;
    for (int i = 0; i < 200; ++i) {
        networking::Connection conn{ static_cast<std::uintptr_t>(i + 1) };
        Player creator("creator", conn);
        std::string code = manager.createLobby(creator);
        CHECK(code.size() == 4);
        CHECK(is_all_digits(code));
        CHECK(seen.insert(code).second);
    }
}

TEST_CASE("joinLobby(): success with valid code, failure with bad code") {
    DummyServer server;
    Messenger messenger(server);
    LobbyManager manager(messenger);

    Player creator("Creator", networking::Connection{ static_cast<std::uintptr_t>(101) });
    std::string code = manager.createLobby(creator);

    Player joiner("Joiner", networking::Connection{ static_cast<std::uintptr_t>(202) });
    std::string ok = manager.joinLobby(code, joiner);
    CHECK(ok.find("Joined") != std::string::npos);

    std::string invalidCode = "0000";
    if (invalidCode == code) invalidCode = "1111";

    std::string bad = manager.joinLobby(invalidCode, joiner);
    CHECK(bad.find("does not exist") != std::string::npos);
}

TEST_CASE("queueMessage + sendQueuedMessages() completes without errors") {
    DummyServer server;
    Messenger messenger(server);
    LobbyManager manager(messenger);

    networking::Connection conn{ static_cast<std::uintptr_t>(303) };
    manager.queueMessage(conn, "Hello test!");
    manager.sendQueuedMessages();
    CHECK(true);
}

TEST_CASE("Player state changes to IN_LOBBY after 'create' command") {
    DummyServer server;
    Messenger messenger(server);
    LobbyManager manager(messenger);
    std::string testName = "testName";

    networking::Connection conn{ static_cast<std::uintptr_t>(404) };
    Player p("Player1", conn);
    p.setState(WAITING_FOR_INITIAL_SETUP);

    manager.handleNewPlayer(p);

    manager.handlePlayerMessage(conn, "create", &testName);
    {
        Player* stored = manager.getPlayerByConnection(conn);
        REQUIRE(stored != nullptr);
        CHECK(stored->getState() == WAITING_FOR_NAME);
    }

    manager.handlePlayerMessage(conn, "playerName", &testName);
    {
        Player* stored = manager.getPlayerByConnection(conn);
        REQUIRE(stored != nullptr);
        CHECK(stored->getState() == IN_LOBBY);
    }
}


TEST_CASE("[manager] handleNewPlayer registers player") {
    DummyServer server; Messenger messenger(server); LobbyManager manager(messenger);
    networking::Connection conn{ static_cast<std::uintptr_t>(7001) };
    Player p("Tester", conn);
    manager.handleNewPlayer(p);
    CHECK(manager.getPlayerByConnection(conn) != nullptr);
}

TEST_CASE("[manager] invalid command keeps player in WAITING_FOR_INITIAL_SETUP") {
    DummyServer server; Messenger messenger(server); LobbyManager manager(messenger);
    networking::Connection conn{ static_cast<std::uintptr_t>(7002) };
    std::string name = "UserX";
    Player p("Tester", conn);
    p.setState(WAITING_FOR_INITIAL_SETUP);
    manager.handleNewPlayer(p);
    manager.handlePlayerMessage(conn, "invalid_command", &name);
    Player* stored = manager.getPlayerByConnection(conn);
    REQUIRE(stored != nullptr);
    CHECK(stored->getState() == WAITING_FOR_INITIAL_SETUP);
}

TEST_CASE("[manager] join with extra whitespace succeeds") {
    DummyServer server; Messenger messenger(server); LobbyManager manager(messenger);

    Player creator("Creator", networking::Connection{ static_cast<std::uintptr_t>(7003) });
    std::string code = manager.createLobby(creator);

    networking::Connection joinConn{ static_cast<std::uintptr_t>(7004) };
    std::string name = "Joiner";
    Player joiner("Joiner", joinConn);
    joiner.setState(WAITING_FOR_INITIAL_SETUP);
    manager.handleNewPlayer(joiner);

    manager.handlePlayerMessage(joinConn, std::string("join   ") + code + "   ", &name);
    {
        Player* stored = manager.getPlayerByConnection(joinConn);
        REQUIRE(stored != nullptr);
        CHECK(stored->getState() == WAITING_FOR_NAME);
    }

    manager.handlePlayerMessage(joinConn, "playerName", &name);
    {
        Player* stored = manager.getPlayerByConnection(joinConn);
        REQUIRE(stored != nullptr);
        CHECK(stored->getState() == IN_LOBBY);
        CHECK(stored->getCurrentLobbyCode() == code);
    }
}


TEST_CASE("[manager] join without code keeps player waiting") {
    DummyServer server; Messenger messenger(server); LobbyManager manager(messenger);
    networking::Connection conn{ static_cast<std::uintptr_t>(7005) };
    std::string name = "UserY";
    Player p("Tester", conn);
    p.setState(WAITING_FOR_INITIAL_SETUP);
    manager.handleNewPlayer(p);
    manager.handlePlayerMessage(conn, "join", &name);
    Player* stored = manager.getPlayerByConnection(conn);
    REQUIRE(stored != nullptr);
    CHECK(stored->getState() == WAITING_FOR_INITIAL_SETUP);
    manager.handlePlayerMessage(conn, "join   ", &name);
    stored = manager.getPlayerByConnection(conn);
    REQUIRE(stored != nullptr);
    CHECK(stored->getState() == WAITING_FOR_INITIAL_SETUP);
}

TEST_CASE("[manager] createLobby produces different codes for different lobbies") {
    DummyServer server; Messenger messenger(server); LobbyManager manager(messenger);
    Player a("A", networking::Connection{ static_cast<std::uintptr_t>(7006) });
    Player b("B", networking::Connection{ static_cast<std::uintptr_t>(7007) });
    std::string c1 = manager.createLobby(a);
    std::string c2 = manager.createLobby(b);
    CHECK(c1 != c2);
}

TEST_CASE("[player] default state is WAITING_FOR_INITIAL_SETUP") {
    Player p("x", networking::Connection{ static_cast<std::uintptr_t>(7101) });
    CHECK(p.getState() == WAITING_FOR_INITIAL_SETUP);
}

TEST_CASE("[player] currentLobbyCode is stored and returned") {
    Player p("x", networking::Connection{ static_cast<std::uintptr_t>(7102) });
    p.setCurrentLobbyCode("1234");
    CHECK(p.getCurrentLobbyCode() == "1234");
}

TEST_CASE("[messenger] welcome message includes all commands") {
    DummyServer server; Messenger msg(server);
    std::string w = msg.generateWelcomeMessage();
    CHECK(w.find("create") != std::string::npos);
    CHECK(w.find("join <code>") != std::string::npos);
    CHECK(w.find("list") != std::string::npos);
}

TEST_CASE("[messenger] lobby created message contains code") {
    DummyServer server; Messenger msg(server);
    std::string text = msg.generateLobbyCreatedMessage("4321");
    CHECK(text.find("4321") != std::string::npos);
}

TEST_CASE("[manager] list command does not crash and can be invoked") {
    DummyServer server; Messenger messenger(server); LobbyManager manager(messenger);
    Player creator1("creator1", networking::Connection{ static_cast<std::uintptr_t>(8001) });
    Player creator2("creator2", networking::Connection{ static_cast<std::uintptr_t>(8002) });
    (void)manager.createLobby(creator1);
    (void)manager.createLobby(creator2);
    networking::Connection viewerConn{ static_cast<std::uintptr_t>(8003) };
    Player viewer("viewer", viewerConn);
    manager.handleNewPlayer(viewer);
    std::string displayName = "viewerName";
    manager.handlePlayerMessage(viewerConn, "list", &displayName);
    CHECK(true);
}

TEST_CASE("[manager] duplicate player name in same lobby is rejected") {
    DummyServer server; Messenger messenger(server); LobbyManager manager(messenger);
    Player creator("creator", networking::Connection{ static_cast<std::uintptr_t>(8101) });
    std::string code = manager.createLobby(creator);
    networking::Connection c1{ static_cast<std::uintptr_t>(8102) };
    networking::Connection c2{ static_cast<std::uintptr_t>(8103) };
    Player j1("joiner1", c1), j2("joiner2", c2);
    j1.setState(WAITING_FOR_INITIAL_SETUP);
    j2.setState(WAITING_FOR_INITIAL_SETUP);
    manager.handleNewPlayer(j1);
    manager.handleNewPlayer(j2);
    std::string name1 = "name1";
    std::string name2 = "name2";
    manager.handlePlayerMessage(c1, "join " + code, &name1);
    manager.handlePlayerMessage(c2, "join " + code, &name2);
    Player* pj1 = manager.getPlayerByConnection(c1);
    Player* pj2 = manager.getPlayerByConnection(c2);
    REQUIRE(pj1 != nullptr);
    REQUIRE(pj2 != nullptr);
    std::string chosen1 = "sampleName";
    manager.handlePlayerMessage(c1, chosen1, &name1);
    CHECK(pj1->getState() == IN_LOBBY);
    std::string chosen2 = "sampleName";
    manager.handlePlayerMessage(c2, chosen2, &name2);
    CHECK(pj2->getState() != IN_LOBBY);
    std::string chosen3 = "sampleName2";
    manager.handlePlayerMessage(c2, chosen3, &name2);
    CHECK(pj2->getState() == IN_LOBBY);
}

TEST_CASE("[manager] invalid player name lengths are rejected until valid") {
    DummyServer server; Messenger messenger(server); LobbyManager manager(messenger);
    Player creator("creator", networking::Connection{ static_cast<std::uintptr_t>(8201) });
    std::string code = manager.createLobby(creator);
    networking::Connection jc{ static_cast<std::uintptr_t>(8202) };
    Player joiner("joiner", jc);
    joiner.setState(WAITING_FOR_INITIAL_SETUP);
    manager.handleNewPlayer(joiner);
    std::string disp = "disp";
    manager.handlePlayerMessage(jc, "join " + code, &disp);
    Player* pj = manager.getPlayerByConnection(jc);
    REQUIRE(pj != nullptr);
    manager.handlePlayerMessage(jc, "", &disp);
    CHECK(pj->getState() != IN_LOBBY);
    manager.handlePlayerMessage(jc, std::string(25, 'X'), &disp);
    CHECK(pj->getState() != IN_LOBBY);
    manager.handlePlayerMessage(jc, "playerName", &disp);
    CHECK(pj->getState() == IN_LOBBY);
}