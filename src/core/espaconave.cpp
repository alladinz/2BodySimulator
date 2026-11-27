#include "core/espaconave.h"

Espaconave::Espaconave(
    const std::string& _nome,
    double _massa,
    const Vetor2D& _posicao,
    const Vetor2D& _velocidade
)
    : Corpo(_nome, _massa, _posicao, _velocidade) {
}

std::string Espaconave::getTipo() const {
    return "Espaconave";
}
