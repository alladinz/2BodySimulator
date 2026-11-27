#include "orbital/orbita.h"

#include "utils/constantes.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
    constexpr double TOL_EXCENTRICIDADE = 1.0e-6;

    double normalizarAngulo(double angulo) {
        const double doisPi = 2.0 * Constantes::PI;
        angulo = std::fmod(angulo, doisPi);
        if (angulo < 0.0) {
            angulo += doisPi;
        }
        return angulo;
    }
}

ElementosOrbitais AnaliseOrbital::analisar(
    const Corpo& corpoCentral,
    const Corpo& corpoOrbitante
) {
    ElementosOrbitais elem{};

    const Vetor2D rVetor = corpoOrbitante.getPosicao() - corpoCentral.getPosicao();
    const Vetor2D vVetor = corpoOrbitante.getVelocidade() - corpoCentral.getVelocidade();
    const double r = rVetor.magnitude();

    if (r == 0.0) {
        throw std::invalid_argument("Os corpos nao podem ocupar a mesma posicao.");
    }

    elem.raioAtual = r;

    const double mu = Constantes::G * corpoCentral.getMassa();
    const double vQuadrado = vVetor.magnitudeQuadrado();

    // Energia especifica e momento angular especifico
    elem.energiaEspecifica = 0.5 * vQuadrado - mu / r;
    elem.momentoAngularEspecifico = rVetor.prodVetorial(vVetor);
    elem.sentidoAntiHorario = elem.momentoAngularEspecifico >= 0.0;

    // Vetor excentricidade
    const double rProdV = rVetor.prodEscalar(vVetor);
    elem.vetorExcentricidade =
        (rVetor * (vQuadrado - mu / r) - vVetor * rProdV) / mu;
    elem.excentricidade = elem.vetorExcentricidade.magnitude();

    if (elem.excentricidade < TOL_EXCENTRICIDADE) {
        elem.tipo = TipoOrbita::Circular;
    } else if (elem.excentricidade < 1.0 - TOL_EXCENTRICIDADE) {
        elem.tipo = TipoOrbita::Eliptica;
    } else if (std::abs(elem.excentricidade - 1.0) <= TOL_EXCENTRICIDADE) {
        elem.tipo = TipoOrbita::Parabolica;
    } else {
        elem.tipo = TipoOrbita::Hiperbolica;
    }

    if (elem.tipo == TipoOrbita::Parabolica) {
        elem.semiEixoMaior = std::numeric_limits<double>::infinity();
    } else {
        elem.semiEixoMaior = -mu / (2.0 * elem.energiaEspecifica);
    }

    const double h = elem.momentoAngularEspecifico;
    elem.semiLadoReto = (h * h) / mu;
    elem.raioPeriastro = elem.semiLadoReto / (1.0 + elem.excentricidade);

    if (elem.tipo == TipoOrbita::Circular || elem.tipo == TipoOrbita::Eliptica) {
        elem.raioApoastro = elem.semiLadoReto / (1.0 - elem.excentricidade);
        elem.periodoOrbital = 2.0 * Constantes::PI
            * std::sqrt(std::pow(elem.semiEixoMaior, 3.0) / mu);
    } else {
        elem.raioApoastro = std::numeric_limits<double>::infinity();
        elem.periodoOrbital = std::numeric_limits<double>::infinity();
    }

    elem.velRadial = rProdV / r;
    elem.velTransversal = elem.momentoAngularEspecifico / r;
    elem.anguloVoo = std::atan2(elem.velRadial, std::abs(elem.velTransversal));

    const double direcao = elem.sentidoAntiHorario ? 1.0 : -1.0;

    if (elem.excentricidade < TOL_EXCENTRICIDADE) {
        elem.angPeriastro = 0.0;
        const double angPosicao = std::atan2(rVetor.getY(), rVetor.getX());
        elem.anomaliaVerdadeira = direcao * angPosicao;
    } else {
        elem.angPeriastro = normalizarAngulo(
            std::atan2(elem.vetorExcentricidade.getY(), elem.vetorExcentricidade.getX())
        );

        const double cosTeta =
            elem.vetorExcentricidade.prodEscalar(rVetor) / (elem.excentricidade * r);
        const double sinTeta =
            direcao * elem.vetorExcentricidade.prodVetorial(rVetor) / (elem.excentricidade * r);

        elem.anomaliaVerdadeira = std::atan2(sinTeta, cosTeta);
    }

    return elem;
}

double AnaliseOrbital::anomaliaVerdadeiraMax(double excentricidade) {
    if (excentricidade < 1.0) {
        return 180.0;
    }
    const double assintotaGraus = std::acos(-1.0 / excentricidade) * 180.0 / Constantes::PI;
    return std::max(1.0, assintotaGraus - 1.0);
}

bool AnaliseOrbital::calcularEstadoInicial(
    double massaCentral,
    const ConfigOrbital& orbital,
    Vetor2D& posicao,
    Vetor2D& velocidade,
    double& raioInicial
) {
    if (massaCentral <= 0.0 || orbital.excentricidade < 0.0 || orbital.semiLadoReto <= 0.0) {
        return false;
    }

    const double mu = Constantes::G * massaCentral;
    const double e = orbital.excentricidade;
    const double p = orbital.semiLadoReto;

    const double maxGraus = anomaliaVerdadeiraMax(e);
    const double nuRad = std::clamp(orbital.anomaliaVerdadeira, -maxGraus, maxGraus)
                       * Constantes::PI / 180.0;
    const double denom = 1.0 + e * std::cos(nuRad);
    if (denom <= 1.0e-9) {
        return false;
    }

    const double r = p / denom;
    raioInicial = r;

    const double dir = orbital.sentidoAntiHorario ? 1.0 : -1.0;
    const double teta = orbital.angPeriastro * Constantes::PI / 180.0 + dir * nuRad;

    const Vetor2D eR(std::cos(teta), std::sin(teta));
    const Vetor2D eT(-dir * std::sin(teta), dir * std::cos(teta));

    const double raizMuSobreP = std::sqrt(mu / p);
    const double vr = raizMuSobreP * e * std::sin(nuRad);
    const double vt = raizMuSobreP * denom;

    posicao = eR * r;
    velocidade = eR * vr + eT * vt;
    return true;
}

const char* AnaliseOrbital::tipoString(TipoOrbita tipo) {
    switch (tipo) {
        case TipoOrbita::Circular:
            return "Circular";
        case TipoOrbita::Eliptica:
            return "Eliptica";
        case TipoOrbita::Parabolica:
            return "Parabolica";
        case TipoOrbita::Hiperbolica:
            return "Hiperbolica";
    }
    return "Desconhecida";
}
