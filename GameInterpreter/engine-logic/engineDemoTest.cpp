#include "engine.h"

#include "GameSpec.h"
#include "Configuration.h"
#include "Constants.h"
#include "Rounds.h"
#include "Setup.h"
#include "Weapons.h"

#include <unordered_map>
#include <utility>
#include <vector>

int main() {
  std::vector<int> players{1, 2, 3, 4};
  Rounds rounds("integer", "The number of rounds to play", std::make_pair(1, 20));
  Setup  setup(rounds);


  //     DUMMY SPEC
  Weapon r{"Rock",     "Scissors"};
  Weapon p{"Paper",    "Rock"};
  Weapon s{"Scissors", "Paper"};
  std::vector<Weapon> weapon_list{r, p, s};
  Weapons weapons(weapon_list);

  Constants constants(weapons);

  std::unordered_map<identifier, expression> vmap_data;
  ValueMap values(vmap_data);

  Configuration cfg(
      std::string("Rock, Paper, Scissors"),
      std::make_pair(2, 6),
      false,
      setup);

  auto spec =  GameSpec(cfg, constants, rounds, setup, values, weapons);
  // End of DUMMY SPEC  

  
  // PreGame Setups: Configurator, Validator, Engine
  // TODO: Merge logic for message_in_queue and message_out_queue
  auto configurator = Configurator(spec);
  auto configResult = configurator.configure();

  auto validator = Validator(spec);
  auto validatorResult = validator.validate();

  auto engine = Engine(spec, players);
  engine.loadGame();
  engine.run();


  return 0;
}