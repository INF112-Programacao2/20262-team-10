#ifndef HISTORICO_HPP
#define HISTORICO_HPP

#include <iostream>

#include <string>

#include "registro.hpp"
#include "medicamento.hpp"

// historico sanitario de um animal
class HistoricoSanitario{
    private:

        RegistroSanitario** registros_;
        int capacidadeTotal_;
        int quantidadeAtual_;

        void aumentarCapacidade();
        void adicionarRegistro(RegistroSanitario *registro);
        int achaUltimoDia(const std::string& nomeMedicamento) const;

    public:

        HistoricoSanitario();
        HistoricoSanitario(const HistoricoSanitario&) = delete;
        HistoricoSanitario& operator=(const HistoricoSanitario&) = delete;

        ~HistoricoSanitario();

        // registra doses e controla carencia
        bool registrarMedicamento(const Medicamento& medicamento, int dia);

        // avanca a carencia
        void avancarDia();

        bool emCarencia() const;

        bool podeAplicar(const Medicamento& medicamento, int dia) const;

        int contVacinas() const;

        int contarPorCategoria(CategoriaMedicamento categoria) const;

        void exibir() const;

        int get_DiasCarenciaRestantes() const;

        double get_CustoTotal() const;

        int get_QuantidadeAtual() const;

        double get_CustoNoPeriodo(int diaInicial, int diaFinal) const;

        // persistencia do historico
        void escreverRegistros(std::ostream& out) const;
        bool lerRegistro(std::istream& in);

};

#endif
