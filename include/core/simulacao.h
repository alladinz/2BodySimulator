#pragma once

#include <memory>
#include <vector>

#include "core/corpo.h"

class ModeloForca;
class Integrador;

class Simulacao {
private:
    std::vector<std::unique_ptr<Corpo>> corpos;
    std::unique_ptr<ModeloForca> modeloForca;
    std::unique_ptr<Integrador> integrador;

    double tempo;

public:
    Simulacao();
    ~Simulacao();

    void adicionarCorpo(std::unique_ptr<Corpo> corpo);
    void limparCorpos();

    const std::vector<std::unique_ptr<Corpo>>& getCorpos() const;
    std::vector<std::unique_ptr<Corpo>>& getCorpos();

    void setModeloForca(std::unique_ptr<ModeloForca> _modeloForca);
    void setIntegrador(std::unique_ptr<Integrador> _integrador);
    const Integrador* getIntegrador() const;

    void calcularAceleracoes();
    void avancar(double dt);

    double getTempo() const;
};
