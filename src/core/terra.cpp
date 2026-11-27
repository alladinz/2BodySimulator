#include "core/terra.h"

#include <stdexcept>

Terra::Terra(
    const std::string& _nome,
    double _massa,
    double _raio,
    const Vetor2D& _posicao,
    const Vetor2D& _velocidade
)
    : Corpo(_nome, _massa, _posicao, _velocidade),
      raio(_raio) {
    if (raio <= 0.0) {
        throw std::invalid_argument("O raio do planeta deve ser maior que zero.");
    }
}

double Terra::getRaio() const {
    return raio;
}

std::string Terra::getTipo() const {
    return "Terra";
}
