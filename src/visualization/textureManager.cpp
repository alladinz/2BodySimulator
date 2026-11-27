#include "visualizacao/texturas.h"

#include <stdexcept>

void Texturas::carregar(const std::string& id, const std::string& caminho) {
    auto textura = std::make_unique<sf::Texture>();
    if (!textura->loadFromFile(caminho)) {
        throw std::runtime_error("Erro ao carregar textura: " + caminho);
    }
    textura->setSmooth(false);
    texturas[id] = std::move(textura);
}

const sf::Texture& Texturas::obter(const std::string& id) const {
    const auto it = texturas.find(id);
    if (it == texturas.end()) {
        throw std::runtime_error("Textura nao encontrada: " + id);
    }
    return *it->second;
}
