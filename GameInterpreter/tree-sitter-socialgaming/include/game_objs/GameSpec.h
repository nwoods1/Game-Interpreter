#pragma once 
#include <utility>
#include "Configuration.h"
#include "Constants.h"
#include "Rounds.h"
#include "Setup.h"
#include "ValueMap.h"
#include "Weapons.h"

class GameSpec {
public:
  GameSpec(Configuration configuration,
           Constants constants,
           Rounds rounds,
           Setup setup,
           ValueMap values,
           Weapons weapons)
    : configuration_(std::move(configuration)),
      constants_(std::move(constants)),
      rounds_(std::move(rounds)),
      setup_(std::move(setup)),
      values_(std::move(values)),
      weapons_(std::move(weapons)) {}

  const Configuration& configuration() const { return configuration_; }
  const Constants& constants() const { return constants_; }
  const Rounds& rounds() const { return rounds_; }
  const Setup& setup() const { return setup_; }
  const ValueMap& values() const { return values_; }
  const Weapons& weapons() const { return weapons_; }

private:
  Configuration configuration_;
  Constants constants_;
  Rounds rounds_;
  Setup setup_;
  ValueMap values_;
  Weapons weapons_;
};