#include "engine.h"
#include <iostream>

struct Message {
  Connection connection;
  std::string text;
};

class Player {
  std::string getName() const;
  networking::Connection getConnection() const;
}

void Engine::loadGame() {
    //Copy per player variables to mutable game state
    //run through Custom Configuration the host included

    std::cout << "[Engine] Loaded game: " << std::endl;
}

void Engine::run() {
    std::cout << "[Engine] Running game loop..." << std::endl;

    std::cout  << "Game Name: " << spec_.configuration().getName() << std::endl;
    
    std::cout << "[Engine] Game execution complete." << std::endl;
}


std::Vector<Message> Engine::step(std::vector<Message> inMsg){
//Dispatches Rule 
}

// make states and keep track of it per s 





//connection through the consstructor


//recieving messages, 
//engine.step(incomming messages by conmnection, )