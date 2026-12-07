#ifndef REGISTRO_HPP
#define REGISTRO_HPP

#include "medicamento.hpp"

#include <string>

/**
 * @file registro.hpp
 * @brief Registro de uma dose de medicamento aplicada.
 */

/**
 * @brief Representa uma dose aplicada de um medicamento.
 *
 * Guarda uma copia do medicamento, o dia e o numero da dose, e conta os dias de carencia que faltam.
 */

class RegistroSanitario{
    private:

        Medicamento medicamento_;
        int diaAplicacao_;
        int numeroDose_;
        int diasCarenciaRestantes_;

    public:

        /**
         * @brief Registra uma dose; a carencia comeca com os dias de carencia do medicamento.
         * @param medicamento medicamento aplicado
         * @param diaAplicacao dia da simulacao em que a dose foi aplicada
         * @param numeroDose numero da dose deste medicamento (1 = primeira)
         */
        RegistroSanitario(const Medicamento& medicamento, int diaAplicacao, int numeroDose);

        RegistroSanitario(const Medicamento& medicamento, int diaAplicacao, int numeroDose, int diasCarenciaRestantes);

        /** @name Getters */
        ///@{
        std::string get_nomeMedicamento() const;     ///< nome do medicamento aplicado
        int get_DiaAplic() const;                    ///< dia da aplicacao
        int get_NumeroDose() const;                  ///< numero da dose (1 = primeira)
        double get_Custo() const;                    ///< custo da dose em reais
        int get_DiasCarenciaRestantes() const;       ///< dias de carencia que ainda faltam
        std::string get_Tipo() const;                ///< categoria do medicamento em texto
        CategoriaMedicamento get_Categoria() const;  ///< categoria do medicamento
        const Medicamento& get_Medicamento() const;
        ///@}

        /** @brief Passa um dia: a carencia diminui um dia (sem ficar negativa). */
        void avancarDia();

        /**
         * @brief Indica se a dose ainda esta em carencia.
         * @return true enquanto houver dias de carencia restantes
         */
        bool emCarencia() const;

};
#endif
