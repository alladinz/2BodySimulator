#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

#include "core/configSimulacao.h"
#include "core/espaconave.h"
#include "core/integrador.h"
#include "core/simulacao.h"
#include "core/terra.h"
#include "fisica/modeloForca.h"
#include "orbital/orbita.h"
#include "utils/constantes.h"
#include "visualizacao/renderSimulacao.h"

namespace {
    std::unique_ptr<Integrador> criarIntegrador(TipoIntegrador tipo) {
        switch (tipo) {
            case TipoIntegrador::RK4:
                return std::make_unique<RK4Integrador>();
            case TipoIntegrador::Euler:
                return std::make_unique<EulerIntegrador>();
        }
        return std::make_unique<RK4Integrador>();
    }

    const char* nomeTipoOrbita(double e) {
        if (e < 1.0e-6) {
            return "Circular";
        }
        if (e < 1.0 - 1.0e-6) {
            return "Eliptica";
        }
        if (std::abs(e - 1.0) <= 1.0e-6) {
            return "Parabolica";
        }
        return "Hiperbolica";
    }

    const char* nomeIntegrador(TipoIntegrador tipo) {
        switch (tipo) {
            case TipoIntegrador::RK4:
                return "Runge-Kutta 4 (RK4)";
            case TipoIntegrador::Euler:
                return "Euler Explicito";
        }
        return "Runge-Kutta 4 (RK4)";
    }

    std::string removerEspacos(const std::string& texto) {
        const auto inicio = texto.find_first_not_of(" \t\r\n");
        if (inicio == std::string::npos) {
            return "";
        }
        const auto fim = texto.find_last_not_of(" \t\r\n");
        return texto.substr(inicio, fim - inicio + 1);
    }

    bool lerLinha(std::string& saida) {
        if (!std::getline(std::cin, saida)) {
            return false;
        }
        saida = removerEspacos(saida);
        return true;
    }

    bool lerNumero(const char* mensagem, double& valor) {
        std::cout << mensagem;
        std::string linha;
        if (!lerLinha(linha)) {
            return false;
        }
        std::replace(linha.begin(), linha.end(), ',', '.');
        try {
            std::size_t lidos = 0;
            const double num = std::stod(linha, &lidos);
            if (lidos != linha.size() || !std::isfinite(num)) {
                std::cout << "  -> Valor invalido.\n";
                return false;
            }
            valor = num;
            return true;
        } catch (...) {
            std::cout << "  -> Valor invalido.\n";
            return false;
        }
    }

    void mostrarMenuConfiguracao(const ConfigSimulacao& config) {
        const ConfigOrbital& orb = config.orbital;
        const double e = orb.excentricidade;
        const double p = orb.semiLadoReto;
        const double rp = p / (1.0 + e);
        const double altPeriastroKm = (rp - ConfigSimulacao::RAIO_TERRA) / 1000.0;
        const bool parabolica = std::abs(e - 1.0) <= 1.0e-6;
        const bool fechada = e < 1.0 - 1.0e-6;

        std::cout << "\n==================================================\n"
                  << "     2-BODY SIMULATOR - CONFIGURAÇÃO INICIAL\n"
                  << "==================================================\n"
                  << std::fixed << std::setprecision(2)
                  << "Corpos fixos:\n"
                  << "  Terra      : Massa = " << std::scientific << std::setprecision(4)
                  << ConfigSimulacao::MASSA_TERRA << " kg | Raio = "
                  << std::fixed << std::setprecision(2)
                  << ConfigSimulacao::RAIO_TERRA / 1000.0 << " km\n"
                  << "  Espaconave : Massa = " << ConfigSimulacao::MASSA_NAVE << " kg\n\n"
                  << "Parametros da simulacao:\n"
                  << "  [1] Excentricidade (e)          : "
                  << std::setprecision(6) << e << " (" << nomeTipoOrbita(e) << ")\n"
                  << std::setprecision(2)
                  << "  [2] Semilado reto (p)           : " << p / 1000.0 << " km\n"
                  << "  [3] Semi-eixo maior (a)         : ";

        if (parabolica) {
            std::cout << "Infinito (Parabolica)\n";
        } else {
            const double a = p / (1.0 - e * e);
            std::cout << a / 1000.0 << " km\n";
        }

        std::cout << "  [4] Altitude do periastro       : " << altPeriastroKm << " km";
        if (fechada) {
            const double ra = p / (1.0 - e);
            std::cout << "  (Apoastro: " << (ra - ConfigSimulacao::RAIO_TERRA) / 1000.0 << " km)";
        }
        std::cout << "\n";

        std::cout << "  [5] Angulo do periastro         : " << orb.angPeriastro << " deg\n"
                  << "  [6] Anomalia verdadeira inicial : " << orb.anomaliaVerdadeira << " deg\n"
                  << "  [7] Sentido da orbita           : "
                  << (orb.sentidoAntiHorario ? "Anti-horario" : "Horario") << "\n"
                  << "  [8] Passo fisico (dt)           : " << config.passoTempo << " s\n"
                  << "  [9] Integrador numerico         : " << nomeIntegrador(config.integrador) << "\n\n";

        Vetor2D pos, vel;
        double raioInicial = 0.0;
        if (AnaliseOrbital::calcularEstadoInicial(
                ConfigSimulacao::MASSA_TERRA, orb, pos, vel, raioInicial)) {
            const double altKm = (raioInicial - ConfigSimulacao::RAIO_TERRA) / 1000.0;
            const double velKmS = vel.magnitude() / 1000.0;
            std::cout << "Previsao inicial:\n"
                      << "  Altitude inicial: " << altKm << " km | "
                      << "Velocidade inicial: " << std::setprecision(4) << velKmS << " km/s";
            if (fechada) {
                const double a = p / (1.0 - e * e);
                const double mu = Constantes::G * ConfigSimulacao::MASSA_TERRA;
                const double periodoMin =
                    (2.0 * Constantes::PI * std::sqrt(std::pow(a, 3.0) / mu)) / 60.0;
                std::cout << std::setprecision(2) << " | Periodo: " << periodoMin << " min";
            }
            std::cout << "\n";

            if (raioInicial <= ConfigSimulacao::RAIO_TERRA) {
                std::cout << "  [!] AVISO: Posicao inicial dentro da Terra (altitude <= 0 km)!\n";
            } else if (rp <= ConfigSimulacao::RAIO_TERRA) {
                std::cout << "  [!] AVISO: Periastro abaixo da superficie (colisao esperada).\n";
            }
        }

        std::cout << "\n  [R] Restaurar valores padrao\n"
                  << "  [0] Iniciar simulacao grafica\n"
                  << "  [Q] Sair\n"
                  << "Escolha uma opcao: ";
    }

    bool configurarPeloTerminal(ConfigSimulacao& config) {
        while (true) {
            mostrarMenuConfiguracao(config);

            std::string opcao;
            if (!lerLinha(opcao)) {
                return false;
            }
            if (opcao.empty()) {
                continue;
            }

            const char tecla = static_cast<char>(std::toupper(static_cast<unsigned char>(opcao[0])));
            ConfigOrbital& orb = config.orbital;

            if (opcao == "0") {
                Vetor2D pos, vel;
                double raioInicial = 0.0;
                if (!AnaliseOrbital::calcularEstadoInicial(
                        ConfigSimulacao::MASSA_TERRA, orb, pos, vel, raioInicial)
                    || raioInicial <= ConfigSimulacao::RAIO_TERRA) {
                    std::cout << "\n[ERRO] A posicao inicial esta dentro da Terra ou e invalida.\n"
                              << "Ajuste excentricidade, semilado reto, semi-eixo, periastro ou anomalia.\n";
                    continue;
                }

                
                const double maxPxPadrao = 590.0;
                double raioRef = raioInicial * 1.4;
                if (orb.excentricidade < 1.0 - 1.0e-6) {
                    raioRef = orb.semiLadoReto / (1.0 - orb.excentricidade);
                }
                if (raioRef / 30000.0 > maxPxPadrao) {
                    config.metroPixel = raioRef / 450.0;
                } else {
                    config.metroPixel = 30000.0;
                }
                return true;
            }

            if (tecla == 'Q') {
                return false;
            }

            if (tecla == 'R') {
                config = ConfigSimulacao{};
                std::cout << "  -> Parametros restaurados para o padrao.\n";
                continue;
            }

            if (opcao == "1") {
                double novoE = 0.0;
                if (lerNumero("Nova excentricidade (e >= 0): ", novoE)) {
                    if (novoE < 0.0) {
                        std::cout << "  -> A excentricidade nao pode ser negativa.\n";
                        continue;
                    }
                    if (std::abs(novoE - 1.0) <= 1.0e-6) {
                        novoE = 1.0;
                    }
                    const double antigoE = orb.excentricidade;
                    if (antigoE < 1.0 - 1.0e-6 && novoE < 1.0 - 1.0e-6) {
                        const double a = orb.semiLadoReto / (1.0 - antigoE * antigoE);
                        orb.semiLadoReto = a * (1.0 - novoE * novoE);
                    } else {
                        const double rp = orb.semiLadoReto / (1.0 + antigoE);
                        orb.semiLadoReto = rp * (1.0 + novoE);
                    }
                    orb.excentricidade = novoE;
                    const double maxNu = AnaliseOrbital::anomaliaVerdadeiraMax(novoE);
                    orb.anomaliaVerdadeira = std::clamp(orb.anomaliaVerdadeira, -maxNu, maxNu);
                }
            } else if (opcao == "2") {
                double pKm = 0.0;
                if (lerNumero("Novo semilado reto p (km, > 0): ", pKm)) {
                    if (pKm <= 0.0) {
                        std::cout << "  -> O semilado reto deve ser maior que zero.\n";
                        continue;
                    }
                    orb.semiLadoReto = pKm * 1000.0;
                }
            } else if (opcao == "3") {
                if (std::abs(orb.excentricidade - 1.0) <= 1.0e-6) {
                    std::cout << "  -> Em orbita parabolica (e = 1), o semi-eixo maior e infinito.\n";
                    continue;
                }
                double aKm = 0.0;
                if (lerNumero("Novo semi-eixo maior a (km): ", aKm)) {
                    if (aKm == 0.0) {
                        std::cout << "  -> O semi-eixo maior nao pode ser zero.\n";
                        continue;
                    }
                    if (orb.excentricidade < 1.0) {
                        if (aKm < 0.0) {
                            std::cout << "  -> Para orbitas fechadas (e < 1), use valor positivo.\n";
                            continue;
                        }
                        orb.semiLadoReto = (aKm * 1000.0) * (1.0 - orb.excentricidade * orb.excentricidade);
                    } else {
                        const double aNeg = -std::abs(aKm) * 1000.0;
                        orb.semiLadoReto = aNeg * (1.0 - orb.excentricidade * orb.excentricidade);
                    }
                }
            } else if (opcao == "4") {
                double altPeriKm = 0.0;
                if (lerNumero("Nova altitude do periastro (km, > 0): ", altPeriKm)) {
                    if (altPeriKm <= 0.0) {
                        std::cout << "  -> A altitude do periastro deve ser maior que zero.\n";
                        continue;
                    }
                    const double rp = ConfigSimulacao::RAIO_TERRA + altPeriKm * 1000.0;
                    orb.semiLadoReto = rp * (1.0 + orb.excentricidade);
                }
            } else if (opcao == "5") {
                double omega = 0.0;
                if (lerNumero("Novo angulo do periastro (graus): ", omega)) {
                    omega = std::fmod(omega, 360.0);
                    if (omega < 0.0) {
                        omega += 360.0;
                    }
                    orb.angPeriastro = omega;
                }
            } else if (opcao == "6") {
                const double maxNu = AnaliseOrbital::anomaliaVerdadeiraMax(orb.excentricidade);
                std::cout << "Intervalo permitido: [-" << std::fixed << std::setprecision(1)
                          << maxNu << ", " << maxNu << "] deg\n";
                double nu = 0.0;
                if (lerNumero("Nova anomalia verdadeira inicial (graus): ", nu)) {
                    orb.anomaliaVerdadeira = std::clamp(nu, -maxNu, maxNu);
                }
            } else if (opcao == "7") {
                orb.sentidoAntiHorario = !orb.sentidoAntiHorario;
                std::cout << "  -> Sentido alterado para: "
                          << (orb.sentidoAntiHorario ? "Anti-horario" : "Horario") << "\n";
            } else if (opcao == "8") {
                double dt = 0.0;
                if (lerNumero("Novo passo fisico dt (s, > 0): ", dt)) {
                    if (dt <= 0.0) {
                        std::cout << "  -> dt deve ser maior que zero.\n";
                        continue;
                    }
                    config.passoTempo = std::clamp(dt, 0.05, 86400.0);
                }
            } else if (opcao == "9") {
                std::cout << "  Escolha o integrador:\n"
                          << "    1 - Runge-Kutta 4 (RK4)\n"
                          << "    2 - Euler Explicito\n"
                          << "  Opcao: ";
                std::string opcaoInt;
                if (lerLinha(opcaoInt)) {
                    if (opcaoInt == "1") {
                        config.integrador = TipoIntegrador::RK4;
                    } else if (opcaoInt == "2") {
                        config.integrador = TipoIntegrador::Euler;
                    } else {
                        std::cout << "  -> Opcao de integrador invalida.\n";
                    }
                }
            } else {
                std::cout << "  -> Opcao invalida.\n";
            }
        }
    }

    void garantirPastaAssets(int argc, char* argv[]) {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path alvo = fs::path("assets") / "sprites" / "earth.png";
        if (fs::exists(alvo, ec)) {
            return;
        }
        if (argc > 0 && argv[0] != nullptr) {
            const fs::path caminhoExe = fs::weakly_canonical(fs::path(argv[0]), ec);
            fs::path dir = caminhoExe.parent_path();
            for (int nivel = 0; nivel < 3 && !dir.empty(); ++nivel) {
                if (fs::exists(dir / alvo, ec)) {
                    fs::current_path(dir, ec);
                    return;
                }
                dir = dir.parent_path();
            }
        }
    }
}

int main(int argc, char* argv[]) {
    garantirPastaAssets(argc, argv);

    ConfigSimulacao config;
    if (!configurarPeloTerminal(config)) {
        return 0;
    }

    try {
        Vetor2D posRanger;
        Vetor2D velRanger;
        double raioInicial = 0.0;
        if (!AnaliseOrbital::calcularEstadoInicial(
                ConfigSimulacao::MASSA_TERRA, config.orbital, posRanger, velRanger, raioInicial)
            || raioInicial <= ConfigSimulacao::RAIO_TERRA) {
            throw std::invalid_argument("Parametros orbitais invalidos para iniciar.");
        }

        Simulacao simulacao;
        simulacao.setModeloForca(std::make_unique<ModeloNewton>());
        simulacao.setIntegrador(criarIntegrador(config.integrador));
        simulacao.adicionarCorpo(std::make_unique<Terra>(
            "Terra", ConfigSimulacao::MASSA_TERRA, ConfigSimulacao::RAIO_TERRA,
            Vetor2D(0.0, 0.0), Vetor2D(0.0, 0.0)
        ));
        simulacao.adicionarCorpo(std::make_unique<Espaconave>(
            "Ranger", ConfigSimulacao::MASSA_NAVE, posRanger, velRanger
        ));
        simulacao.calcularAceleracoes();

        RenderSimulacao renderizador(config, "2-Body Simulator");
        renderizador.run(simulacao);
    } catch (const std::exception& e) {
        std::cerr << "\n[ERRO] Falha ao executar a simulacao grafica: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
