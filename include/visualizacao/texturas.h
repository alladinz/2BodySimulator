#pragma once

#include <SFML/Graphics.hpp>

#include <memory>
#include <string>
#include <unordered_map>

class Texturas {
private:
    std::unordered_map<std::string, std::unique_ptr<sf::Texture>> texturas;

public:
    void carregar(const std::string& id, const std::string& caminho);
    const sf::Texture& obter(const std::string& id) const;
};
