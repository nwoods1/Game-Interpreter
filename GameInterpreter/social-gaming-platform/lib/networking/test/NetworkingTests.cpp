#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include "Server.h"
#include "Client.h"

#include <unordered_map>
#include <deque>
#include <string>

class DummyServer : public networking::Server {
public:
    DummyServer()
    : networking::Server(
        0,
        "<html><body>ok</body></html>",
        [](networking::Connection) {},
        [](networking::Connection) {}
    ) {}
};

TEST_CASE("connections_with_same_id_are_equal") {
    networking::Connection a{10};
    networking::Connection b{10};
    networking::Connection c{11};
    CHECK(a == b);
    CHECK_FALSE(a == c);
}

TEST_CASE("connection_can_be_used_in_unordered_map") {
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> m;
    networking::Connection a{1};
    networking::Connection b{2};
    m[a] = "one";
    m[b] = "two";
    CHECK(m[a] == "one");
    CHECK(m[b] == "two");
}

TEST_CASE("message_keeps_connection_and_text") {
    networking::Connection c{25};
    networking::Message msg{c, "hi"};
    CHECK(msg.connection.id == 25);
    CHECK(msg.text == "hi");
}

TEST_CASE("server_basic_calls") {
    DummyServer s;
    CHECK_NOTHROW(s.update());
    auto msgs = s.receive();
    CHECK(msgs.empty());
    std::deque<networking::Message> out;
    CHECK_NOTHROW(s.send(out));
    CHECK_NOTHROW(s.disconnect(networking::Connection{999}));
}

TEST_CASE("client_basic_calls") {
    networking::Client c("localhost", "8080");
    CHECK_NOTHROW(c.update());
    CHECK_NOTHROW(c.send(""));
    auto text = c.receive();
    CHECK(text.empty());
}
