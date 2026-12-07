#ifndef SACA_RACAO_HPP
#define SACA_RACAO_HPP

#include <string>

/**
 * @file sacaRacao.hpp
 * @brief Estruturas simples de racao: o cadastro de uma saca e o consumo diario por tipo.
 */

/**
 * @brief Tipo de racao cadastrado pelo usuario.
 *
 * O usuario guarda tres sacas: "Racao Engorda", "Racao Avulsa" e "Racao Recria".
 */
struct SacaRacao {
    std::string name; ///< nome do tipo de racao (ex.: "Racao Engorda")
    double peso;      ///< peso da saca em kg
    double preco;     ///< preco da saca em reais
};

/**
 * @brief Consumo diario de racao por tipo (em sacas).
 */
struct ConsumoRacao {
    double engorda = 0.0; ///< sacas de racao de engorda
    double avulsa = 0.0;  ///< sacas de racao avulsa
    double recria = 0.0;  ///< sacas de racao de recria
};

#endif
