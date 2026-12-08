#include "registro.hpp"

#include <stdexcept>

RegistroSanitario::RegistroSanitario(const Medicamento& medicamento, int diaAplicacao, int numeroDose)
    :medicamento_(medicamento), diaAplicacao_(diaAplicacao), numeroDose_(numeroDose), diasCarenciaRestantes_(medicamento.get_diasCarencia()){

        if(diaAplicacao_ < 0) throw std::invalid_argument("O dia de aplicacao nao pode ser negativo!");
        if(numeroDose_ <= 0) throw std::invalid_argument("O numero da dose deve ser maior que zero!");

    }

RegistroSanitario::RegistroSanitario(const Medicamento& medicamento, int diaAplicacao, int numeroDose, int diasCarenciaRestantes)
    :medicamento_(medicamento), diaAplicacao_(diaAplicacao), numeroDose_(numeroDose), diasCarenciaRestantes_(diasCarenciaRestantes){

    if(diaAplicacao_ < 0) throw std::invalid_argument("O dia de aplicacao nao pode ser negativo!");
    if(numeroDose_ <= 0) throw std::invalid_argument("O numero da dose deve ser maior que zero!");
    if(diasCarenciaRestantes_ < 0) diasCarenciaRestantes_ = 0;
}

void RegistroSanitario::avancarDia(){
    if(diasCarenciaRestantes_ > 0){
        diasCarenciaRestantes_--;
    }
}

// carencia resta enquanto houver dias
bool RegistroSanitario::emCarencia() const{
    return diasCarenciaRestantes_ > 0;
}

std::string RegistroSanitario::get_nomeMedicamento() const{
    return medicamento_.get_Nome();
}

int RegistroSanitario::get_DiaAplic() const{
    return diaAplicacao_;
}

int RegistroSanitario::get_NumeroDose() const{
    return numeroDose_;
}

double RegistroSanitario::get_Custo() const{
    return medicamento_.get_custo();
}

int RegistroSanitario::get_DiasCarenciaRestantes() const{
    return diasCarenciaRestantes_;
}

std::string RegistroSanitario::get_Tipo() const{
    return medicamento_.get_Tipo();
}

CategoriaMedicamento RegistroSanitario::get_Categoria() const{
    return medicamento_.get_Categoria();
}

const Medicamento& RegistroSanitario::get_Medicamento() const{
    return medicamento_;
}