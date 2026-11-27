# 2-Body Simulator — Simulador Orbital (Terra – Espaçonave)

> Trabalho Final da disciplina **Programação III (C++)**  
> **Nomes:** Abdeel Fernandes da Cruz, Heloisa Bett Ramos, Lívia Marangoni

---

## 1. Descrição do Projeto

O **2-Body Simulator** é uma aplicação desenvolvida em C++20 que simula numericamente o movimento gravitacional bidimensional de uma espaçonave em órbita ao redor da Terra.

O programa possui duas etapas integradas:
1. **Configuração inicial via terminal**: menu que permite ajustar os parâmetros orbitais keplerianos e numéricos com prévia do resultado antes de iniciar.
2. **Visualização gráfica**: renderização 2D da Terra, da espaçonave e de sua trajetória orbital, acompanhada de um painel de dados instantânea (elementos orbitais e energia mecânica).

---

## 2. Funcionalidades

### Configuração Inicial no Terminal
Antes da abertura da janela gráfica, o usuário pode configurar:
- **Excentricidade (e)**: órbitas circular (e = 0), elíptica (0 < e < 1), parabólica (e = 1) ou hiperbólica (e > 1).
- **Semilado reto (p)** e **Semi-eixo maior (a)** sincronizados automaticamente.
- **Altitude do periápice** (com cálculo automático do apoápice em órbitas fechadas).
- **Ângulo do periápice (omega)** e **Anomalia verdadeira inicial**.
- **Sentido da órbita** (anti-horário ou horário).
- **Passo físico (Delta t)** e **Integrador numérico** (**Runge-Kutta 4** ou **Euler Explícito**).

> As propriedades físicas dos corpos são mantidas fixas: Terra (M = 5,972e24 kg, R = 6371 km) e Espaçonave (m = 1000 kg).

### Visualização e Dados em Tempo Real
- **Controles básicos na interface**: Pausar/Retomar, Reiniciar (para os parâmetros iniciais configurados), Reset Camera e controle de velocidade da simulação de 0.125x até 2048x.
- **Dados da espaçonave**: altitude, distância ao centro da Terra, velocidade escalar, radial e transversal.
- **Elementos orbitais instantâneos** (AnaliseOrbital): classificação da órbita, excentricidade, semilado reto, semi-eixo maior, altitudes de periápice e apoápice, período orbital, anomalia verdadeira, ângulo de voo e sentido.
- **Análise física** (Energia): energia cinética, energia potencial gravitacional, energia mecânica total, erro relativo de energia e momento linear.
- **Detecção de colisão**: pausa automaticamente a simulação se a espaçonave atingir a superfície da Terra.

---

## 3. Estrutura de Pastas

2BodySimulator/
├── CMakeLists.txt
├── assets/
│   └── sprites/
│       ├── earth.png
│       └── rocket_on.png
├── docs/
│   ├── README.md
│   ├── relatorio-prog3.pdf
│   ├── 2bodysimulator-apresentacao.pdf
│   └── 2bodysimulator-UML.pdf
├── include/
│   ├── core/
│   │   ├── configSimulacao.h
│   │   ├── corpo.h
│   │   ├── espaconave.h
│   │   ├── integrador.h
│   │   ├── simulacao.h
│   │   └── terra.h
│   ├── fisica/
│   │   ├── energia.h
│   │   └── modeloForca.h
│   ├── math/
│   │   └── vetor.h
│   ├── orbital/
│   │   └── orbita.h
│   ├── utils/
│   │   └── constantes.h
│   └── visualizacao/
│       ├── renderSimulacao.h
│       └── texturas.h
└── src/
    ├── main.cpp
    ├── core/
    │   ├── corpo.cpp
    │   ├── espaconave.cpp
    │   ├── integradores.cpp
    │   ├── simulacao.cpp
    │   └── terra.cpp
    ├── fisica/
    │   ├── energia.cpp
    │   └── newtonianGravity.cpp
    ├── orbital/
    │   └── orbita.cpp
    └── visualization/
        ├── simulationRenderer.cpp
        └── textureManager.cpp

---

## 4. Dependências e Compilação

### Pré-requisitos
- Compilador C++ compatível com C++20.
- CMake
- Git
- Bibliotecas gráficas baixadas e compiladas automaticamente via CMake:
  - SFML
  - Dear ImGui
  - ImGui-SFML

### Compilando e Executando

# Build do projeto (2BodySimulator/)
cmake -S . -B build
cmake --build build -j4

# Executar o simulador
./build/2BodySim

---

## 5. Controles na Janela Gráfica

| Ação | Atalho / Entrada |
|---|---|
| Pausar / Retomar simulação | Espaço |
| Aumentar / Diminuir velocidade | Seta Cima / Seta Baixo |
| Mover câmera | Arrastar com botão esquerdo do mouse |
| Zoom na posição do cursor | Scroll do mouse |
| Resetar câmera | R ou botão Reset Camera |
| Encerrar programa | Esc ou fechar janela |