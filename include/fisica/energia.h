#pragma once

#include "math/vetor.h"

class Simulacao;

class Energia {
public:
    static double energiaCinetica(const Simulacao& simulacao);
    static double energiaPotencial(const Simulacao& simulacao);
    static double energiaTotal(const Simulacao& simulacao);
    static Vetor2D momentoLinear(const Simulacao& simulacao);
    static double erroRelativo(double energiaInicial, double energiaAtual);
};
