#include "core/simulacao.h"

#include "core/integrador.h"
#include "fisica/modeloForca.h"

#include <stdexcept>

Simulacao::Simulacao() : tempo(0.0) {}

Simulacao::~Simulacao() = default;

void Simulacao::adicionarCorpo(std::unique_ptr<Corpo> corpo) {
    if (!corpo) {
        throw std::invalid_argument("Nao e possivel adicionar um corpo nulo.");
    }
    corpos.push_back(std::move(corpo));
}

void Simulacao::limparCorpos() {
    corpos.clear();
    tempo = 0.0;
}

const std::vector<std::unique_ptr<Corpo>>& Simulacao::getCorpos() const {
    return corpos;
}

std::vector<std::unique_ptr<Corpo>>& Simulacao::getCorpos() {
    return corpos;
}

void Simulacao::setModeloForca(std::unique_ptr<ModeloForca> _modeloForca) {
    if (!_modeloForca) {
        throw std::invalid_argument("Modelo de forca nao pode ser nulo.");
    }
    modeloForca = std::move(_modeloForca);
}

void Simulacao::setIntegrador(std::unique_ptr<Integrador> _integrador) {
    if (!_integrador) {
        throw std::invalid_argument("Integrador nao pode ser nulo.");
    }
    integrador = std::move(_integrador);
}

const Integrador* Simulacao::getIntegrador() const {
    return integrador.get();
}

void Simulacao::calcularAceleracoes() {
    if (!modeloForca) {
        throw std::runtime_error("Nenhum modelo de forca definido.");
    }
    modeloForca->calcularAceleracao(*this);
}

void Simulacao::avancar(double dt) {
    if (!integrador) {
        throw std::runtime_error("Nenhum integrador definido.");
    }
    if (dt <= 0.0) {
        throw std::invalid_argument("O passo de tempo deve ser maior que zero.");
    }

    integrador->passo(*this, dt);
    tempo += dt;
}

double Simulacao::getTempo() const {
    return tempo;
}
