#pragma once

#include "core/corpo.h"

class Terra : public Corpo {
private:
    double raio;

public:
    Terra(
        const std::string& _nome,
        double _massa,
        double _raio,
        const Vetor2D& _posicao,
        const Vetor2D& _velocidade
    );

    double getRaio() const;

    std::string getTipo() const override;
};