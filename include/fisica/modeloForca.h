#pragma once

class Simulacao;

class ModeloForca {
public:
    virtual ~ModeloForca() = default;

    virtual void calcularAceleracao(Simulacao& simulacao) const = 0;
};

class ModeloNewton : public ModeloForca {
public:
    void calcularAceleracao(Simulacao& simulacao) const override;
};
