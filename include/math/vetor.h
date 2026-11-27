#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Vetor N-dimensional
template <typename T, std::size_t N>
class Vetor {
    static_assert(N > 0, "A dimensao do vetor deve ser maior que zero.");
    static_assert(std::is_arithmetic_v<T>, "O tipo do vetor deve ser numerico.");

private:
    std::array<T, N> componentes{};

public:
    Vetor() = default;

    template <typename... Args, std::enable_if_t<
            sizeof...(Args) == N && (std::is_convertible_v<std::decay_t<Args>, T> && ...), int> = 0
    >
    explicit Vetor(Args&&... valores)
        : componentes{static_cast<T>(std::forward<Args>(valores))...} {}

    T& operator[](std::size_t indice) {
        return componentes.at(indice);
    }

    const T& operator[](std::size_t indice) const {
        return componentes.at(indice);
    }

    T getX() const {
        static_assert(N >= 1, "getX precisa de pelo menos 1 dimensao.");
        return componentes[0];
    }

    T getY() const {
        static_assert(N >= 2, "getY precisa de pelo menos 2 dimensoes.");
        return componentes[1];
    }

    double magnitudeQuadrado() const {
        double soma = 0.0;
        for (const T& comp : componentes) {
            const double valor = static_cast<double>(comp);
            soma += valor * valor;
        }
        return soma;
    }

    double magnitude() const {
        return std::sqrt(magnitudeQuadrado());
    }

    double prodEscalar(const Vetor& outro) const {
        double resultado = 0.0;
        for (std::size_t i = 0; i < N; ++i) {
            resultado += static_cast<double>(componentes[i])
                       * static_cast<double>(outro.componentes[i]);
        }
        return resultado;
    }

    double prodVetorial(const Vetor& outro) const {
        static_assert(N == 2, "Produto vetorial 2D definido apenas para vetores 2D.");
        return static_cast<double>(componentes[0]) * static_cast<double>(outro.componentes[1])
             - static_cast<double>(componentes[1]) * static_cast<double>(outro.componentes[0]);
    }

    Vetor operator+(const Vetor& outro) const {
        Vetor resultado;
        for (std::size_t i = 0; i < N; ++i) {
            resultado.componentes[i] = componentes[i] + outro.componentes[i];
        }
        return resultado;
    }

    Vetor operator-(const Vetor& outro) const {
        Vetor resultado;
        for (std::size_t i = 0; i < N; ++i) {
            resultado.componentes[i] = componentes[i] - outro.componentes[i];
        }
        return resultado;
    }

    Vetor operator*(T escalar) const {
        Vetor resultado;
        for (std::size_t i = 0; i < N; ++i) {
            resultado.componentes[i] = componentes[i] * escalar;
        }
        return resultado;
    }

    Vetor operator/(T escalar) const {
        if (escalar == static_cast<T>(0)) {
            throw std::invalid_argument("Divisao por zero em Vetor.");
        }
        Vetor resultado;
        for (std::size_t i = 0; i < N; ++i) {
            resultado.componentes[i] = componentes[i] / escalar;
        }
        return resultado;
    }

    Vetor& operator+=(const Vetor& outro) {
        for (std::size_t i = 0; i < N; ++i) {
            componentes[i] += outro.componentes[i];
        }
        return *this;
    }
};

template <typename T, std::size_t N>
Vetor<T, N> operator*(T escalar, const Vetor<T, N>& vetor) {
    return vetor * escalar;
}

using Vetor2D = Vetor<double, 2>;
