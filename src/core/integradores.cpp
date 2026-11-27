#include "core/integrador.h"

#include "core/simulacao.h"

#include <vector>

void EulerIntegrador::passo(Simulacao& simulacao, double dt) {
    simulacao.calcularAceleracoes();

    auto& corpos = simulacao.getCorpos();
    for (auto& corpo : corpos) {
        const Vetor2D novaVelocidade = corpo->getVelocidade() + corpo->getAceleracao() * dt;
        const Vetor2D novaPosicao = corpo->getPosicao() + corpo->getVelocidade() * dt;

        corpo->setVelocidade(novaVelocidade);
        corpo->setPosicao(novaPosicao);
    }
}

const char* EulerIntegrador::getNome() const {
    return "Euler Explicito";
}

void RK4Integrador::passo(Simulacao& simulacao, double dt) {
    auto& corpos = simulacao.getCorpos();
    const std::size_t qtdCorpos = corpos.size();

    std::vector<Vetor2D> posicoesIniciais;
    std::vector<Vetor2D> velocidadesIniciais;
    posicoesIniciais.reserve(qtdCorpos);
    velocidadesIniciais.reserve(qtdCorpos);

    for (const auto& corpo : corpos) {
        posicoesIniciais.push_back(corpo->getPosicao());
        velocidadesIniciais.push_back(corpo->getVelocidade());
    }

    std::vector<Vetor2D> k1Pos(qtdCorpos), k1Vel(qtdCorpos);
    std::vector<Vetor2D> k2Pos(qtdCorpos), k2Vel(qtdCorpos);
    std::vector<Vetor2D> k3Pos(qtdCorpos), k3Vel(qtdCorpos);
    std::vector<Vetor2D> k4Pos(qtdCorpos), k4Vel(qtdCorpos);

    // K1
    simulacao.calcularAceleracoes();
    for (std::size_t i = 0; i < qtdCorpos; ++i) {
        k1Pos[i] = velocidadesIniciais[i];
        k1Vel[i] = corpos[i]->getAceleracao();
    }

    // K2
    for (std::size_t i = 0; i < qtdCorpos; ++i) {
        corpos[i]->setPosicao(posicoesIniciais[i] + k1Pos[i] * (dt * 0.5));
        corpos[i]->setVelocidade(velocidadesIniciais[i] + k1Vel[i] * (dt * 0.5));
    }
    simulacao.calcularAceleracoes();
    for (std::size_t i = 0; i < qtdCorpos; ++i) {
        k2Pos[i] = corpos[i]->getVelocidade();
        k2Vel[i] = corpos[i]->getAceleracao();
    }

    // K3
    for (std::size_t i = 0; i < qtdCorpos; ++i) {
        corpos[i]->setPosicao(posicoesIniciais[i] + k2Pos[i] * (dt * 0.5));
        corpos[i]->setVelocidade(velocidadesIniciais[i] + k2Vel[i] * (dt * 0.5));
    }
    simulacao.calcularAceleracoes();
    for (std::size_t i = 0; i < qtdCorpos; ++i) {
        k3Pos[i] = corpos[i]->getVelocidade();
        k3Vel[i] = corpos[i]->getAceleracao();
    }

    // K4
    for (std::size_t i = 0; i < qtdCorpos; ++i) {
        corpos[i]->setPosicao(posicoesIniciais[i] + k3Pos[i] * dt);
        corpos[i]->setVelocidade(velocidadesIniciais[i] + k3Vel[i] * dt);
    }
    simulacao.calcularAceleracoes();
    for (std::size_t i = 0; i < qtdCorpos; ++i) {
        k4Pos[i] = corpos[i]->getVelocidade();
        k4Vel[i] = corpos[i]->getAceleracao();
    }

    // Final
    for (std::size_t i = 0; i < qtdCorpos; ++i) {
        const Vetor2D deltaPos =
            (k1Pos[i] + k2Pos[i] * 2.0 + k3Pos[i] * 2.0 + k4Pos[i]) * (dt / 6.0);
        const Vetor2D deltaVel =
            (k1Vel[i] + k2Vel[i] * 2.0 + k3Vel[i] * 2.0 + k4Vel[i]) * (dt / 6.0);

        corpos[i]->setPosicao(posicoesIniciais[i] + deltaPos);
        corpos[i]->setVelocidade(velocidadesIniciais[i] + deltaVel);
    }

    simulacao.calcularAceleracoes();
}

const char* RK4Integrador::getNome() const {
    return "Runge-Kutta 4";
}
