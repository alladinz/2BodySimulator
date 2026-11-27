#pragma once

#include "core/corpo.h"

class Espaconave : public Corpo {
public:
    Espaconave(
        const std::string& _nome,
        double _massa,
        const Vetor2D& _posicao,
        const Vetor2D& _velocidade
    );

    std::string getTipo() const override;
};
