#include <imgui.h>
#include <imgui-SFML.h>

#include "visualizacao/renderSimulacao.h"

#include "core/integrador.h"
#include "core/terra.h"
#include "fisica/energia.h"
#include "orbital/orbita.h"
#include "utils/constantes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <random>
#include <stdexcept>

namespace {
    constexpr float OFFSET_ARTE_FOGUETE = 180.0f;
    constexpr float ESCALA_ESPACONAVE = 2.0f;
    constexpr std::size_t MAX_PONTOS_TRAJETORIA = 20000;
    constexpr int MAX_PASSOS_POR_QUADRO = 2000;
    constexpr double ESCALA_TEMPO_MAX = 2048.0;
    constexpr double ESCALA_TEMPO_MIN = 0.125;

    constexpr int QTD_ESTRELAS = 260;
    constexpr unsigned int SEMENTE_ESTRELAS = 42u;
    constexpr float BRILHO_ESTRELAS = 0.85f;
    constexpr float TAMANHO_MAX_ESTRELA = 2.5f;

    struct ShutDownGUI {
        bool ativo = false;
        ~ShutDownGUI() {
            if (ativo) {
                ImGui::SFML::Shutdown();
            }
        }
    };
}

RenderSimulacao::RenderSimulacao(
    const ConfigSimulacao& _config,
    const char* titulo
)
    : janela(sf::VideoMode({_config.larguraJanela, _config.alturaJanela}), titulo),
      pausado(false),
      escalaTempo(256.0),
      panning(false),
      ultimaPosicaoMouse(0, 0),
      nivelZoom(1.0f),
      centroTerra(50.0f, 50.0f),
      diametroTerra(100.0f),
      config(_config),
      impacto(false),
      energiaReferencia(0.0) {
    if (config.metroPixel <= 0.0 || config.passoTempo <= 0.0) {
        throw std::invalid_argument("metroPixel e passoTempo devem ser positivos.");
    }

    janela.setFramerateLimit(60);

    camera = janela.getDefaultView();
    tamanhoBaseCamera = camera.getSize();
    camera.setCenter({0.0f, 0.0f});
    janela.setView(camera);

    texturas.carregar("earth", "assets/sprites/earth.png");
    texturas.carregar("rocket_on", "assets/sprites/rocket_on.png");

    medirSpriteTerra();
    gerarEstrelas();
}

void RenderSimulacao::medirSpriteTerra() {
    const sf::Image imagem = texturas.obter("earth").copyToImage();
    const sf::Vector2u tamanho = imagem.getSize();

    unsigned int minX = tamanho.x, minY = tamanho.y;
    unsigned int maxX = 0, maxY = 0;
    bool opaco = false;

    for (unsigned int y = 0; y < tamanho.y; ++y) {
        for (unsigned int x = 0; x < tamanho.x; ++x) {
            if (imagem.getPixel({x, y}).a > 200) {
                minX = std::min(minX, x);
                minY = std::min(minY, y);
                maxX = std::max(maxX, x);
                maxY = std::max(maxY, y);
                opaco = true;
            }
        }
    }

    if (opaco) {
        centroTerra = {
            static_cast<float>(minX + maxX + 1) * 0.5f,
            static_cast<float>(minY + maxY + 1) * 0.5f
        };
        const float largura = static_cast<float>(maxX - minX + 1);
        const float altura = static_cast<float>(maxY - minY + 1);
        diametroTerra = (largura + altura) * 0.5f;
    } else {
        centroTerra = {static_cast<float>(tamanho.x) * 0.5f, static_cast<float>(tamanho.y) * 0.5f};
        diametroTerra = static_cast<float>(std::min(tamanho.x, tamanho.y));
    }
}

void RenderSimulacao::gerarEstrelas() {
    estrelas.clear();
    estrelas.reserve(static_cast<std::size_t>(QTD_ESTRELAS));

    std::mt19937 gerador(SEMENTE_ESTRELAS);
    std::uniform_real_distribution<float> distPos(0.0f, 1.0f);
    std::uniform_real_distribution<float> distTam(0.35f, 1.0f);
    std::uniform_real_distribution<float> distOpacidade(0.30f, 1.0f);
    std::uniform_int_distribution<int> distCor(0, 9);

    for (int i = 0; i < QTD_ESTRELAS; ++i) {
        Estrela e;
        e.nx = distPos(gerador);
        e.ny = distPos(gerador);
        e.tamanho = distTam(gerador);
        e.opacidade = distOpacidade(gerador);

        const int sorteio = distCor(gerador);
        if (sorteio == 0) {
            e.cor = sf::Color(185, 215, 255);
        } else if (sorteio == 1) {
            e.cor = sf::Color(255, 235, 195);
        } else {
            e.cor = sf::Color(245, 248, 255);
        }
        estrelas.push_back(e);
    }
}

sf::Vector2f RenderSimulacao::fisicaParaCena(const Vetor2D& posicaoRelativa) const {
    // Eixo Y positivo para baixo no SFML
    return {
        static_cast<float>(posicaoRelativa.getX() / config.metroPixel),
        static_cast<float>(-posicaoRelativa.getY() / config.metroPixel)
    };
}

void RenderSimulacao::resetarCamera() {
    nivelZoom = 1.0f;
    camera.setCenter({0.0f, 0.0f});
    camera.setSize(tamanhoBaseCamera);
    janela.setView(camera);
}

void RenderSimulacao::aplicarZoomNoPixel(const sf::Vector2i& posicaoPixel, float fator) {
    constexpr float ZOOM_MIN = 0.01f;
    constexpr float ZOOM_MAX = 100.0f;

    const float zoomAlvo = std::clamp(nivelZoom * fator, ZOOM_MIN, ZOOM_MAX);
    const float fatorReal = zoomAlvo / nivelZoom;

    const sf::Vector2f antes = janela.mapPixelToCoords(posicaoPixel, camera);
    camera.zoom(fatorReal);
    const sf::Vector2f depois = janela.mapPixelToCoords(posicaoPixel, camera);

    camera.move({antes.x - depois.x, antes.y - depois.y});
    nivelZoom = zoomAlvo;
    janela.setView(camera);
}

void RenderSimulacao::desenharEstrelas() {
    const sf::View cameraPadrao = janela.getDefaultView();
    janela.setView(cameraPadrao);

    const sf::Vector2f tamanhoTela = cameraPadrao.getSize();
    const float largura = std::max(1.0f, tamanhoTela.x);
    const float altura = std::max(1.0f, tamanhoTela.y);

    const sf::Vector2f centroCam = camera.getCenter();
    const float paralaxeX = -centroCam.x * 0.04f;
    const float paralaxeY = -centroCam.y * 0.04f;

    sf::VertexArray vertices(sf::PrimitiveType::Triangles);
    vertices.resize(estrelas.size() * 6);

    for (std::size_t i = 0; i < estrelas.size(); ++i) {
        const Estrela& s = estrelas[i];
        float x = std::fmod(s.nx * largura + paralaxeX, largura);
        float y = std::fmod(s.ny * altura + paralaxeY, altura);
        if (x < 0.0f) { x += largura; }
        if (y < 0.0f) { y += altura; }

        const float meioTam = 0.5f * std::max(1.0f, TAMANHO_MAX_ESTRELA * s.tamanho);
        const std::uint8_t alfa = static_cast<std::uint8_t>(
            std::clamp(BRILHO_ESTRELAS * s.opacidade * 255.0f, 0.0f, 255.0f)
        );
        const sf::Color cor(s.cor.r, s.cor.g, s.cor.b, alfa);

        const std::size_t v = i * 6;
        vertices[v + 0] = {{x - meioTam, y - meioTam}, cor};
        vertices[v + 1] = {{x + meioTam, y - meioTam}, cor};
        vertices[v + 2] = {{x + meioTam, y + meioTam}, cor};
        vertices[v + 3] = {{x - meioTam, y - meioTam}, cor};
        vertices[v + 4] = {{x + meioTam, y + meioTam}, cor};
        vertices[v + 5] = {{x - meioTam, y + meioTam}, cor};
    }

    janela.draw(vertices);
}

void RenderSimulacao::desenharTerra(const Corpo& corpo) {
    sf::Sprite sprite(texturas.obter("earth"));
    sprite.setOrigin(centroTerra);
    sprite.setPosition({0.0f, 0.0f});

    float escala = 2.0f;
    if (const auto* terra = dynamic_cast<const Terra*>(&corpo)) {
        const float diametroDesejadoPx = std::max(
            14.0f,
            static_cast<float>(2.0 * terra->getRaio() / config.metroPixel)
        );
        escala = diametroDesejadoPx / std::max(1.0f, diametroTerra);
    }

    sprite.setScale({escala, escala});
    janela.draw(sprite);
}

void RenderSimulacao::desenharEspaconave(const Corpo& espaconave, const Corpo& terra) {
    const Vetor2D posRel = espaconave.getPosicao() - terra.getPosicao();
    const Vetor2D velRel = espaconave.getVelocidade() - terra.getVelocidade();

    const sf::Texture& textura = texturas.obter("rocket_on");
    sf::Sprite sprite(textura);

    const sf::Vector2u tamanho = textura.getSize();
    sprite.setOrigin({static_cast<float>(tamanho.x) * 0.5f, static_cast<float>(tamanho.y) * 0.5f});
    sprite.setPosition(fisicaParaCena(posRel));
    sprite.setScale({ESCALA_ESPACONAVE, ESCALA_ESPACONAVE});

    const double angGraus = std::atan2(-velRel.getY(), velRel.getX()) * 180.0 / Constantes::PI;
    sprite.setRotation(sf::degrees(static_cast<float>(angGraus) + OFFSET_ARTE_FOGUETE));

    janela.draw(sprite);
}

void RenderSimulacao::desenharTrajetoria() {
    if (trajetoria.size() < 2) {
        return;
    }

    sf::VertexArray linha(sf::PrimitiveType::LineStrip, trajetoria.size());
    for (std::size_t i = 0; i < trajetoria.size(); ++i) {
        linha[i].position = fisicaParaCena(trajetoria[i]);
        linha[i].color = sf::Color(200, 200, 200, 150);
    }
    janela.draw(linha);
}

void RenderSimulacao::processarEventos() {
    while (const std::optional evento = janela.pollEvent()) {
        ImGui::SFML::ProcessEvent(janela, *evento);

        if (evento->is<sf::Event::Closed>()) {
            janela.close();
        }

        if (const auto* redim = evento->getIf<sf::Event::Resized>()) {
            tamanhoBaseCamera = {
                static_cast<float>(redim->size.x),
                static_cast<float>(redim->size.y)
            };
            camera.setSize({tamanhoBaseCamera.x * nivelZoom, tamanhoBaseCamera.y * nivelZoom});
            janela.setView(camera);
        }

        if (const auto* tecla = evento->getIf<sf::Event::KeyPressed>()) {
            if (!ImGui::GetIO().WantCaptureKeyboard) {
                // FECHA
                if (tecla->scancode == sf::Keyboard::Scancode::Escape) {
                    janela.close();
                }
                // PAUSA
                else if (tecla->scancode == sf::Keyboard::Scancode::Space && !impacto) {
                    pausado = !pausado;
                } 
                // ACELERA TEMPO
                else if (tecla->scancode == sf::Keyboard::Scancode::Up) {
                    escalaTempo = std::min(escalaTempo * 2.0, ESCALA_TEMPO_MAX);
                } 
                // REDUZ TEMPO
                else if (tecla->scancode == sf::Keyboard::Scancode::Down) {
                    escalaTempo = std::max(escalaTempo * 0.5, ESCALA_TEMPO_MIN);
                } 
                // RESETAR CÂMERA
                else if (tecla->scancode == sf::Keyboard::Scancode::R) {
                    resetarCamera();
                }
            }
        }

        // ZOOM
        if (const auto* scroll = evento->getIf<sf::Event::MouseWheelScrolled>()) {
            if (!ImGui::GetIO().WantCaptureMouse && scroll->wheel == sf::Mouse::Wheel::Vertical) {
                aplicarZoomNoPixel(scroll->position, std::pow(0.85f, scroll->delta));
            }
        }

        // PANNING
        if (const auto* clique = evento->getIf<sf::Event::MouseButtonPressed>()) {
            if (!ImGui::GetIO().WantCaptureMouse && clique->button == sf::Mouse::Button::Left) {
                panning = true;
                ultimaPosicaoMouse = clique->position;
            }
        }

        if (const auto* soltou = evento->getIf<sf::Event::MouseButtonReleased>()) {
            if (soltou->button == sf::Mouse::Button::Left) {
                panning = false;
            }
        }

        if (const auto* moveu = evento->getIf<sf::Event::MouseMoved>()) {
            if (panning) {
                const sf::Vector2f antes = janela.mapPixelToCoords(ultimaPosicaoMouse, camera);
                const sf::Vector2f agora = janela.mapPixelToCoords(moveu->position, camera);
                camera.move({antes.x - agora.x, antes.y - agora.y});
                ultimaPosicaoMouse = moveu->position;
                janela.setView(camera);
            }
        }
    }
}

void RenderSimulacao::run(Simulacao& simulacao) {
    if (simulacao.getCorpos().size() < 2 || !simulacao.getIntegrador()) {
        throw std::invalid_argument(
            "A simulação precisa de integrador e ao menos dois corpos para iniciar."
        );
    }

    impacto = false;
    pausado = false;
    energiaReferencia = Energia::energiaTotal(simulacao);

    trajetoria.clear();
    const auto& corposIniciais = simulacao.getCorpos();
    trajetoria.push_back(corposIniciais[1]->getPosicao() - corposIniciais[0]->getPosicao());
    resetarCamera();

    if (!ImGui::SFML::Init(janela)) {
        throw std::runtime_error("Falha ao inicializar ImGui-SFML.");
    }
    ShutDownGUI ShutDownGUI{true};

    sf::Clock relogio;
    double acumulador = 0.0;

    while (janela.isOpen()) {
        processarEventos();
        if (!janela.isOpen()) {
            break;
        }

        const sf::Time delta = relogio.restart();
        ImGui::SFML::Update(janela, delta);

        const double dt = config.passoTempo;
        const double tempoQuadro = std::min(static_cast<double>(delta.asSeconds()), 0.25);

        if (!pausado && !impacto) {
            acumulador += tempoQuadro * escalaTempo;
        } else {
            acumulador = 0.0;
        }

        const double maxAcumulado = dt * static_cast<double>(MAX_PASSOS_POR_QUADRO);
        if (acumulador > maxAcumulado) {
            acumulador = maxAcumulado;
        }

        int passos = 0;
        while (acumulador >= dt && passos < MAX_PASSOS_POR_QUADRO) {
            simulacao.avancar(dt);

            const auto& corpos = simulacao.getCorpos();
            const Vetor2D posRel = corpos[1]->getPosicao() - corpos[0]->getPosicao();
            trajetoria.push_back(posRel);

            if (trajetoria.size() > MAX_PONTOS_TRAJETORIA) {
                trajetoria.erase(trajetoria.begin());
            }

            const double distancia = posRel.magnitude();
            if (distancia <= ConfigSimulacao::RAIO_TERRA || distancia == 0.0) {
                impacto = true;
                pausado = true;
                acumulador = 0.0;
                break;
            }

            acumulador -= dt;
            ++passos;
        }

        janela.clear(sf::Color(12, 14, 22));
        desenharEstrelas();

        janela.setView(camera);
        desenharTrajetoria();

        const auto& corposCena = simulacao.getCorpos();
        if (corposCena.size() >= 2) {
            desenharTerra(*corposCena[0]);
            desenharEspaconave(*corposCena[1], *corposCena[0]);
        }

        desenharPainel(simulacao);

        ImGui::SFML::Render(janela);
        janela.display();
    }
}

void RenderSimulacao::desenharPainel(Simulacao& simulacao) {
    const auto& corpos = simulacao.getCorpos();
    if (corpos.size() < 2) {
        return;
    }

    const Corpo& terra = *corpos[0];
    const Corpo& espaconave = *corpos[1];

    ImGui::SetNextWindowPos(ImVec2(15.0f, 15.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360.0f, 0.0f), ImGuiCond_FirstUseEver);

    ImGui::Begin("2-Body Simulator");

    ImGui::TextUnformatted("CONTROLES DE VISUALIZAÇÃO");
    ImGui::Separator();

    if (impacto) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f),
            "IMPACTO COM A SUPERFÍCIE DETECTADO!");
    }

    ImGui::Text("Estado: %s",
        impacto ? "Impacto (Pausado)" : (pausado ? "Pausado" : "Executando"));

    if (ImGui::Button(pausado ? "Retomar" : "Pausar") && !impacto) {
        pausado = !pausado;
    }

    ImGui::SameLine();
    if (ImGui::Button("Reset Camera")) {
        resetarCamera();
    }

    float escalaFloat = static_cast<float>(escalaTempo);
    if (ImGui::SliderFloat("Velocidade", &escalaFloat,
                           static_cast<float>(ESCALA_TEMPO_MIN),
                           static_cast<float>(ESCALA_TEMPO_MAX),
                           "%.2fx",
                           ImGuiSliderFlags_Logarithmic)) {
        escalaTempo = static_cast<double>(escalaFloat);
    }

    if (ImGui::Button("0.5x")) {
        escalaTempo = std::max(escalaTempo * 0.5, ESCALA_TEMPO_MIN);
    }
    ImGui::SameLine();
    if (ImGui::Button("2x")) {
        escalaTempo = std::min(escalaTempo * 2.0, ESCALA_TEMPO_MAX);
    }
    ImGui::SameLine();
    ImGui::Text("Atual: %.2fx", escalaTempo);

    ImGui::Spacing();
    ImGui::TextUnformatted("SIMULAÇÃO");
    ImGui::Separator();
    ImGui::Text("Tempo: %.2f min (%.2f h)",
        simulacao.getTempo() / 60.0, simulacao.getTempo() / 3600.0);
    ImGui::Text("Passo dt: %.2f s", config.passoTempo);
    if (const Integrador* integ = simulacao.getIntegrador()) {
        ImGui::Text("Integrador: %s", integ->getNome());
    }

    const Vetor2D posRel = espaconave.getPosicao() - terra.getPosicao();
    const Vetor2D velRel = espaconave.getVelocidade() - terra.getVelocidade();
    const double raio = posRel.magnitude();
    const double velocidade = velRel.magnitude();
    const double altitude = raio - ConfigSimulacao::RAIO_TERRA;

    ImGui::Spacing();
    ImGui::TextUnformatted("ESPAÇONAVE");
    ImGui::Separator();
    ImGui::Text("Nome: %s (%s)", espaconave.getNome().c_str(), espaconave.getTipo().c_str());
    ImGui::Text("Massa: %.1f kg", espaconave.getMassa());
    ImGui::Text("Altitude: %.2f km", altitude / 1000.0);
    ImGui::Text("Distancia ao centro: %.2f km", raio / 1000.0);
    ImGui::Text("Velocidade: %.4f km/s", velocidade / 1000.0);

    if (raio > 0.0) {
        const ElementosOrbitais orbita = AnaliseOrbital::analisar(terra, espaconave);

        ImGui::Text("Vel. radial: %.4f km/s", orbita.velRadial / 1000.0);
        ImGui::Text("Vel. transversal: %.4f km/s", orbita.velTransversal / 1000.0);

        ImGui::Spacing();
        ImGui::TextUnformatted("ELEMENTOS ORBITAIS");
        ImGui::Separator();
        ImGui::Text("Tipo: %s", AnaliseOrbital::tipoString(orbita.tipo));
        ImGui::Text("Excentricidade: %.6f", orbita.excentricidade);
        ImGui::Text("Semilado reto: %.2f km", orbita.semiLadoReto / 1000.0);

        if (std::isfinite(orbita.semiEixoMaior)) {
            ImGui::Text("Semi-eixo maior: %.2f km", orbita.semiEixoMaior / 1000.0);
        }
        ImGui::Text("Altitude periastro: %.2f km",
            (orbita.raioPeriastro - ConfigSimulacao::RAIO_TERRA) / 1000.0);
        if (std::isfinite(orbita.raioApoastro)) {
            ImGui::Text("Altitude apoastro: %.2f km",
                (orbita.raioApoastro - ConfigSimulacao::RAIO_TERRA) / 1000.0);
        }
        if (std::isfinite(orbita.periodoOrbital)) {
            ImGui::Text("Periodo orbital: %.2f min", orbita.periodoOrbital / 60.0);
        }
        ImGui::Text("Anomalia verdadeira: %.2f deg", orbita.anomaliaVerdadeira * 180.0 / Constantes::PI);
        ImGui::Text("Ângulo de voo: %.2f deg", orbita.anguloVoo * 180.0 / Constantes::PI);
        ImGui::Text("Sentido: %s", orbita.sentidoAntiHorario ? "Anti-horario" : "Horario");
    }

    ImGui::Spacing();
    ImGui::TextUnformatted("ANALISE FÍSICA");
    ImGui::Separator();
    const double ec = Energia::energiaCinetica(simulacao);
    const double ep = Energia::energiaPotencial(simulacao);
    const double et = ec + ep;
    const Vetor2D momento = Energia::momentoLinear(simulacao);

    ImGui::Text("Energia cinética: %.4e J", ec);
    ImGui::Text("Energia potencial: %.4e J", ep);
    ImGui::Text("Energia total: %.4e J", et);
    if (std::abs(energiaReferencia) > 1.0e-12) {
        const double erro = Energia::erroRelativo(energiaReferencia, et);
        ImGui::Text("Erro rel. energia: %.4e %%", erro * 100.0);
    }
    ImGui::Text("Momento linear: %.3e kg*m/s", momento.magnitude());

    ImGui::End();
}
