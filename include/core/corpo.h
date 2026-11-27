#pragma once

#include <string>
#include "math/vetor.h"

class Corpo {
private:
    std::string nome;
    double massa;

    Vetor2D posicao;
    Vetor2D velocidade;
    Vetor2D aceleracao;

protected:
    Corpo(const Corpo&) = default;
    Corpo(Corpo&&) noexcept = default;
    Corpo& operator=(const Corpo&) = default;
    Corpo& operator=(Corpo&&) noexcept = default;

public:
    Corpo(
        const std::string& _nome,
        double _massa,
        const Vetor2D& _posicao,
        const Vetor2D& _velocidade
    );

    virtual ~Corpo() = default;

    const std::string& getNome() const;
    double getMassa() const;

    const Vetor2D& getPosicao() const;
    const Vetor2D& getVelocidade() const;
    const Vetor2D& getAceleracao() const;

    void setPosicao(const Vetor2D& _posicao);
    void setVelocidade(const Vetor2D& _velocidade);
    void setAceleracao(const Vetor2D& _aceleracao);

    virtual std::string getTipo() const = 0;
};
