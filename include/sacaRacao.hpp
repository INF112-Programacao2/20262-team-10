#ifndef SACA_RACAO_HPP
#define SACA_RACAO_HPP

#include <string>

// saca de racao com nome, peso e preco
struct SacaRacao {
    std::string name;
    double peso;
    double preco;
};

// consumo diario por tipo de racao
struct ConsumoRacao {
    double engorda = 0.0;
    double avulsa = 0.0;
    double recria = 0.0;
};

#endif
