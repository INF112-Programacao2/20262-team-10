#ifndef SACA_RACAO_HPP
#define SACA_RACAO_HPP

#include <string>

// Tipo de racao cadastrado pelo usuario.
struct SacaRacao {
    std::string name;
    double peso;
    double preco;
};

// Consumo diario de racao por tipo (em sacas).
struct ConsumoRacao {
    double engorda = 0.0;
    double avulsa = 0.0;
    double recria = 0.0;
};

#endif