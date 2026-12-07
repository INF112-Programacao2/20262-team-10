#ifndef REGISTROBAIXA_HPP
#define REGISTROBAIXA_HPP

#include <string>

/**
 * @file registroBaixa.hpp
 * @brief Registro financeiro da saida de um animal do rebanho (venda ou morte).
 */

/** @brief Tipo de baixa: venda ou morte. */
enum TipoBaixa { VENDA, MORTE };

/**
 * @brief Guarda os dados financeiros de uma venda ou morte.
 *
 * Na morte o valor recebido e sempre zero; o resultado e o valor recebido menos o custo investido.
 */
class RegistroBaixa {
    private:
        std::string idAnimal_;
        std::string tipoAnimal_;
        TipoBaixa tipoBaixa_;
        double valorRecebido_;     // dinheiro recebido na venda
        double custoInvestido_;    // dinheiro total gasto com o animal ate a baixa
        int diaBaixa_;             // dia da simulacao em que ocorreu

    public:
        /**
         * @brief Cria o registro da baixa.
         * @param idAnimal ID do animal
         * @param tipoAnimal tipo do animal ("vaca", "touro", "boicorte" ou "bezerro")
         * @param tipoBaixa VENDA ou MORTE
         * @param valorRecebido valor da venda em reais (ignorado na morte, que vira 0)
         * @param custoInvestido total gasto com o animal ate a baixa
         * @param diaBaixa dia da simulacao em que ocorreu
         */
        RegistroBaixa(std::string idAnimal, std::string tipoAnimal, TipoBaixa tipoBaixa,
                      double valorRecebido, double custoInvestido, int diaBaixa);

        /** @name Getters */
        ///@{
        std::string get_IdAnimal() const;    ///< ID do animal
        std::string get_TipoAnimal() const;  ///< tipo do animal
        TipoBaixa get_TipoBaixa() const;     ///< VENDA ou MORTE
        double get_ValorRecebido() const;    ///< valor recebido (0 na morte)
        double get_CustoInvestido() const;   ///< total gasto com o animal
        int get_DiaBaixa() const;            ///< dia da simulacao da baixa
        ///@}

        /** @return true se a baixa foi uma venda */
        bool foiVenda() const;
        /** @return true se a baixa foi uma morte */
        bool foiMorte() const;

        /**
         * @brief Resultado financeiro da baixa.
         * @return valor recebido menos o custo investido (negativo = prejuizo)
         */
        double get_Resultado() const;

        /** @brief Imprime uma linha com dia, tipo, animal, valores e se deu lucro ou prejuizo. */
        void exibir() const;
};

#endif
