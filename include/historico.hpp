#ifndef HISTORICO_HPP
#define HISTORICO_HPP

#include <iostream>

#include <string>

#include "registro.hpp"
#include "medicamento.hpp"

/**
 * @file historico.hpp
 * @brief Historico sanitario (medicamentos aplicados) de um animal.
 */

/**
 * @brief Armazena e consulta os registros de medicamentos de um animal.
 *
 * Vetor dinamico de RegistroSanitario* que dobra de capacidade quando enche.
 */
class HistoricoSanitario{
    private:

        RegistroSanitario** registros_;
        int capacidadeTotal_;
        int quantidadeAtual_;

        void aumentarCapacidade();
        void adicionarRegistro(RegistroSanitario *registro);
        int achaUltimoDia(const std::string& nomeMedicamento) const;

    public:

        /** @brief Cria um historico vazio. */
        HistoricoSanitario();
        HistoricoSanitario(const HistoricoSanitario&) = delete;
        HistoricoSanitario& operator=(const HistoricoSanitario&) = delete;

        /** @brief Libera todos os registros. */
        ~HistoricoSanitario();

        /**
         * @brief Registra a aplicacao de um medicamento em um dia (se podeAplicar permitir).
         * @param medicamento medicamento aplicado
         * @param dia dia da simulacao
         * @return true se a dose foi registrada; false se o intervalo entre doses nao permitiu
         */
        bool registrarMedicamento(const Medicamento& medicamento, int dia);

        /** @brief Passa um dia em todos os registros (a carencia de cada dose diminui). */
        void avancarDia();

        /**
         * @brief Indica se alguma dose ainda esta em carencia.
         * @return true se ao menos um registro estiver em carencia
         */
        bool emCarencia() const;

        /**
         * @brief Verifica o intervalo entre doses antes de aplicar.
         * @param medicamento medicamento que se quer aplicar
         * @param dia dia da simulacao
         * @return true se nunca foi aplicado ou se ja passou o intervalo; false para dia negativo ou dose unica repetida
         */
        bool podeAplicar(const Medicamento& medicamento, int dia) const;

        /** @return quantidade de doses de vacina registradas */
        int contVacinas() const;

        /**
         * @brief Conta os registros de uma categoria.
         * @param categoria categoria procurada
         * @return quantos registros existem dessa categoria
         */
        int contarPorCategoria(CategoriaMedicamento categoria) const;

        /** @brief Imprime todos os registros do historico. */
        void exibir() const;

        /** @return maior numero de dias de carencia restantes entre os registros (0 se nenhum) */
        int get_DiasCarenciaRestantes() const;

        /** @return soma do custo de todas as doses */
        double get_CustoTotal() const;

        /** @return quantidade de registros no historico */
        int get_QuantidadeAtual() const;

        /**
         * @brief Custo das doses aplicadas num intervalo de dias.
         * @param diaInicial primeiro dia do intervalo (inclusive)
         * @param diaFinal ultimo dia do intervalo (inclusive)
         * @return soma do custo das doses aplicadas no intervalo
         */

        double get_CustoNoPeriodo(int diaInicial, int diaFinal) const;

        /** @brief Escreve os registros no arquivo de historico sanitario. */
        void escreverRegistros(std::ostream& out) const;
        /** @brief Le um registro gravado por escreverRegistros(). @return false se faltar algum campo */
        bool lerRegistro(std::istream& in);

};

#endif
