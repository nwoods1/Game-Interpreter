#pragma once

class Validator{
public:
    explicit Validator(std::shared_ptr<GameSpec> spec)
        : spec_(std::move(spec)) {}

    //Change to custom errors or structs?
    std::string validate();
private:
    std::shared_ptr<GameSpec> spec_;
}
