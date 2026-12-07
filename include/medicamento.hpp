#ifndef MEDICAMENTO_HPP
#define MEDICAMENTO_HPP

#include <string>

/**
 * @file medicamento.hpp
 * @brief Medicamentos que podem ser aplicados nos animais.
 */

/**
 * @brief Categorias de medicamento.
 */
enum CategoriaMedicamento {
    VACINA,            ///< vacina (conta no total de vacinas do animal)
    ANTIBIOTICO,       ///< antibiotico
    VERMIFUGO,         ///< vermifugo
    ANTI_INFLAMATORIO, ///< anti-inflamatorio
    OUTRO              ///< qualquer outro tipo
};

/**
 * @brief Descreve um medicamento, seu custo e sua carencia.
 */
class Medicamento {
    private:
        std::string nome_;
        CategoriaMedicamento categoria_;
        int intervaloDoses_;   // dias entre doses (0 = dose unica)
        double custo_;         // custo por dose em reais
        int diasCarencia_;     // dias de carencia apos a aplicacao

    public:
        /**
         * @brief Cria um medicamento validando os dados.
         * @param nome nome do medicamento (nao pode ser vazio)
         * @param categoria categoria do medicamento
         * @param intervaloDoses dias minimos entre doses (0 = dose unica)
         * @param custo custo por dose em reais (nao negativo)
         * @param diasCarencia dias de carencia apos cada aplicacao (nao negativo)
         * @throw std::invalid_argument se algum valor for invalido
         */
        Medicamento(std::string nome, CategoriaMedicamento categoria, int intervaloDoses, double custo, int diasCarencia);

        /** @name Getters */
        ///@{
        std::string get_Nome() const;                ///< nome do medicamento
        std::string get_Tipo() const;                ///< categoria em texto (ex.: "Vacina")
        CategoriaMedicamento get_Categoria() const;  ///< categoria do medicamento
        int get_Intervalo() const;                   ///< dias entre doses (0 = dose unica)
        double get_custo() const;                    ///< custo por dose em reais
        int get_diasCarencia() const;                ///< dias de carencia apos a aplicacao
        ///@}

        /**
         * @brief Indica se o medicamento e uma vacina.
         * @return true se a categoria for VACINA
         */
        bool ehVacina() const;

};

#endif
