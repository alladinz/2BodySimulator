#include "core/corpo.h"

#include <stdexcept>

Corpo::Corpo(
    const std::string& _nome,
    double _massa,
    const Vetor2D& _posicao,
    const Vetor2D& _velocidade
)
    : nome(_nome),
      massa(_massa),
      posicao(_posicao),
      velocidade(_velocidade),
      aceleracao(0.0, 0.0) {
    if (massa <= 0.0) {
        throw std::invalid_argument("A massa do corpo deve ser maior que zero.");
    }
}

const std::string& Corpo::getNome() const {
    return nome;
}

double Corpo::getMassa() const {
    return massa;
}

const Vetor2D& Corpo::getPosicao() const {
    return posicao;
}

const Vetor2D& Corpo::getVelocidade() const {
    return velocidade;
}

const Vetor2D& Corpo::getAceleracao() const {
    return aceleracao;
}

void Corpo::setPosicao(const Vetor2D& _posicao) {
    posicao = _posicao;
}

void Corpo::setVelocidade(const Vetor2D& _velocidade) {
    velocidade = _velocidade;
}

void Corpo::setAceleracao(const Vetor2D& _aceleracao) {
    aceleracao = _aceleracao;
}
