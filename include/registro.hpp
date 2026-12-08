#ifndef REGISTRO_HPP
#define REGISTRO_HPP

#include "medicamento.hpp"

#include <string>

// dose aplicada no historico sanitario
class RegistroSanitario{
    private:

        Medicamento medicamento_;
        int diaAplicacao_;
        int numeroDose_;
        int diasCarenciaRestantes_;

    public:

        RegistroSanitario(const Medicamento& medicamento, int diaAplicacao, int numeroDose);

        RegistroSanitario(const Medicamento& medicamento, int diaAplicacao, int numeroDose, int diasCarenciaRestantes);

        std::string get_nomeMedicamento() const;
        int get_DiaAplic() const;
        int get_NumeroDose() const;
        double get_Custo() const;
        int get_DiasCarenciaRestantes() const;
        std::string get_Tipo() const;
        CategoriaMedicamento get_Categoria() const;
        const Medicamento& get_Medicamento() const;

        void avancarDia();

        // controle de carencia
        bool emCarencia() const;

};
#endif
