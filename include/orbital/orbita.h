#pragma once

#include "core/configSimulacao.h"
#include "core/corpo.h"
#include "math/vetor.h"

enum class TipoOrbita {
    Circular,
    Eliptica,
    Parabolica,
    Hiperbolica
};

// Elementos orbitais
struct ElementosOrbitais {
    TipoOrbita tipo;

    double energiaEspecifica;
    double momentoAngularEspecifico;

    Vetor2D vetorExcentricidade;
    double excentricidade;

    double semiEixoMaior;
    double semiLadoReto;

    double raioPeriastro;
    double raioApoastro;
    double periodoOrbital;

    double angPeriastro;
    double raioAtual;
    double anomaliaVerdadeira;

    double velRadial;
    double velTransversal;
    double anguloVoo;

    bool sentidoAntiHorario;
};

class AnaliseOrbital {
public:
    static ElementosOrbitais analisar(
        const Corpo& corpoCentral,
        const Corpo& corpoOrbitante
    );

    static bool calcularEstadoInicial(
        double massaCentral,
        const ConfigOrbital& orbital,
        Vetor2D& posicao,
        Vetor2D& velocidade,
        double& raioInicial
    );

    static double anomaliaVerdadeiraMax(double excentricidade);
    static const char* tipoString(TipoOrbita tipo);
};