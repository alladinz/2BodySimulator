#pragma once

#include <SFML/Graphics.hpp>

#include <vector>

#include "core/configSimulacao.h"
#include "core/simulacao.h"
#include "math/vetor.h"
#include "visualizacao/texturas.h"

// SFML + ImGui
class RenderSimulacao {
private:
    struct Estrela {
        float nx = 0.0f;
        float ny = 0.0f;
        float tamanho = 1.0f;
        float opacidade = 1.0f;
        sf::Color cor = sf::Color::White;
    };

    sf::RenderWindow janela;
    sf::View camera;
    sf::Vector2f tamanhoBaseCamera;

    std::vector<Vetor2D> trajetoria;

    bool pausado;
    double escalaTempo;

    bool panning;
    sf::Vector2i ultimaPosicaoMouse;
    float nivelZoom;

    Texturas texturas;
    std::vector<Estrela> estrelas;
    sf::Vector2f centroTerra;
    float diametroTerra;

    ConfigSimulacao config;
    bool impacto;
    double energiaReferencia;

    sf::Vector2f fisicaParaCena(const Vetor2D& posicaoRelativa) const;
    void resetarCamera();
    void aplicarZoomNoPixel(const sf::Vector2i& posicaoPixel, float fator);

    void medirSpriteTerra();
    void gerarEstrelas();

    void processarEventos();
    void desenharEstrelas();
    void desenharTerra(const Corpo& terra);
    void desenharEspaconave(const Corpo& espaconave, const Corpo& terra);
    void desenharTrajetoria();
    void desenharPainel(Simulacao& simulacao);

public:
    RenderSimulacao(
        const ConfigSimulacao& _config,
        const char* titulo
    );

    void run(Simulacao& simulacao);
};
