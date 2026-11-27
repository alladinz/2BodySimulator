#pragma once

class Simulacao;

class Integrador {
public:
    virtual ~Integrador() = default;

    virtual void passo(Simulacao& simulacao, double dt) = 0;
    virtual const char* getNome() const = 0;
};

// Euler
class EulerIntegrador : public Integrador {
public:
    void passo(Simulacao& simulacao, double dt) override;
    const char* getNome() const override;
};

// Runge-Kutta
class RK4Integrador : public Integrador {
public:
    void passo(Simulacao& simulacao, double dt) override;
    const char* getNome() const override;
};
