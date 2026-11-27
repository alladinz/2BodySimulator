#include "fisica/energia.h"

#include "core/simulacao.h"
#include "utils/constantes.h"

#include <cmath>
#include <stdexcept>

double Energia::energiaCinetica(const Simulacao& simulacao) {
    double total = 0.0;
    for (const auto& corpo : simulacao.getCorpos()) {
        total += 0.5 * corpo->getMassa() * corpo->getVelocidade().magnitudeQuadrado();
    }
    return total;
}

double Energia::energiaPotencial(const Simulacao& simulacao) {
    double total = 0.0;
    const auto& corpos = simulacao.getCorpos();

    for (std::size_t i = 0; i < corpos.size(); ++i) {
        for (std::size_t j = i + 1; j < corpos.size(); ++j) {
            const Vetor2D deslocamento = corpos[j]->getPosicao() - corpos[i]->getPosicao();
            const double distancia = deslocamento.magnitude();
            if (distancia == 0.0) {
                continue;
            }

            total -= Constantes::G * corpos[i]->getMassa() * corpos[j]->getMassa() / distancia;
        }
    }

    return total;
}

double Energia::energiaTotal(const Simulacao& simulacao) {
    return energiaCinetica(simulacao) + energiaPotencial(simulacao);
}

Vetor2D Energia::momentoLinear(const Simulacao& simulacao) {
    Vetor2D momentoTotal(0.0, 0.0);
    for (const auto& corpo : simulacao.getCorpos()) {
        momentoTotal += corpo->getVelocidade() * corpo->getMassa();
    }
    return momentoTotal;
}

double Energia::erroRelativo(double energiaInicial, double energiaAtual) {
    if (energiaInicial == 0.0) {
        throw std::invalid_argument("A energia inicial nao pode ser zero para calcular o erro.");
    }
    return std::abs(energiaAtual - energiaInicial) / std::abs(energiaInicial);
}
