#pragma once

#include "utils/constantes.h"

enum class TipoIntegrador {
    Euler,
    RK4
};

struct ConfigOrbital {
    double excentricidade = 0.5;
    double semiLadoReto = (Constantes::RAIO_TERRA + 500.0e3) * 1.5; // p = r_p * (1 + e)
    double angPeriastro = 0.0;
    double anomaliaVerdadeira = 0.0;
    bool sentidoAntiHorario = true;
};

struct ConfigSimulacao {
    static constexpr double MASSA_TERRA = Constantes::MASSA_TERRA;
    static constexpr double RAIO_TERRA = Constantes::RAIO_TERRA;
    static constexpr double MASSA_NAVE = 1000.0;

    ConfigOrbital orbital;
    TipoIntegrador integrador = TipoIntegrador::RK4;

    double passoTempo = 1.0;
    double metroPixel = 30000.0;

    unsigned int larguraJanela = 1200;
    unsigned int alturaJanela = 800;
};
