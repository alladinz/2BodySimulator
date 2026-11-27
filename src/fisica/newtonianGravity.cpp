#include "fisica/modeloForca.h"

#include "core/simulacao.h"
#include "utils/constantes.h"

#include <cmath>

void ModeloNewton::calcularAceleracao(Simulacao& simulacao) const {
    auto& corpos = simulacao.getCorpos();

    for (auto& corpo : corpos) {
        corpo->setAceleracao(Vetor2D(0.0, 0.0));
    }

    for (std::size_t i = 0; i < corpos.size(); ++i) {
        Vetor2D aceleracaoTotal(0.0, 0.0);

        for (std::size_t j = 0; j < corpos.size(); ++j) {
            if (i == j) {
                continue;
            }

            const Vetor2D deslocamento = corpos[j]->getPosicao() - corpos[i]->getPosicao();
            const double distanciaQuadrado = deslocamento.magnitudeQuadrado();
            if (distanciaQuadrado == 0.0) {
                continue;
            }

            const double distancia = std::sqrt(distanciaQuadrado);
            const Vetor2D direcao = deslocamento / distancia;
            const double moduloAceleracao =
                Constantes::G * corpos[j]->getMassa() / distanciaQuadrado;

            aceleracaoTotal += direcao * moduloAceleracao;
        }

        corpos[i]->setAceleracao(aceleracaoTotal);
    }
}
