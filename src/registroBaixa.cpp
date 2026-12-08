#include <iostream>
#include "registroBaixa.hpp"

#include <stdexcept>

RegistroBaixa::RegistroBaixa(std::string idAnimal, std::string tipoAnimal, TipoBaixa tipoBaixa,
    double valorRecebido, double custoInvestido, int diaBaixa)
    :idAnimal_(idAnimal), tipoAnimal_(tipoAnimal), tipoBaixa_(tipoBaixa),
    valorRecebido_(valorRecebido), custoInvestido_(custoInvestido), diaBaixa_(diaBaixa) {

    if (idAnimal_.empty()) throw std::invalid_argument("O ID do animal nao pode ser vazio!");
    if (tipoAnimal_.empty()) throw std::invalid_argument("O tipo do animal nao pode ser vazio!");
    if (custoInvestido_ < 0.0) throw std::invalid_argument("O custo investido nao pode ser negativo!");
    if (diaBaixa_ < 0) throw std::invalid_argument("O dia da baixa nao pode ser negativo!");

    if (tipoBaixa_ == MORTE) {
        valorRecebido_ = 0.0;
    } else if (valorRecebido_ < 0.0) {
        throw std::invalid_argument("O valor recebido na venda nao pode ser negativo!");
    }
}

std::string RegistroBaixa::get_IdAnimal() const{
    return idAnimal_;
}
std::string RegistroBaixa::get_TipoAnimal() const{
    return tipoAnimal_;
}
TipoBaixa RegistroBaixa::get_TipoBaixa() const{
    return tipoBaixa_;
}
double RegistroBaixa::get_ValorRecebido() const{
    return valorRecebido_; }

double RegistroBaixa::get_CustoInvestido() const{
    return custoInvestido_; }

int RegistroBaixa::get_DiaBaixa() const{
    return diaBaixa_; }

bool RegistroBaixa::foiVenda() const{
    return tipoBaixa_ == VENDA; }

bool RegistroBaixa::foiMorte() const{
    return tipoBaixa_ == MORTE; }

// resultado = valor recebido - custo investido
double RegistroBaixa::get_Resultado() const {
    return valorRecebido_ - custoInvestido_;
}

// mostra os dados da baixa e o resultado
void RegistroBaixa::exibir() const{
    std::cout << "Dia " << diaBaixa_ << " | "
              << (foiVenda() ? "VENDA" : "MORTE") << " | "
              << tipoAnimal_ << " " << idAnimal_
              << " | recebido R$ " << valorRecebido_
              << " | investido R$ " << custoInvestido_
              << " | resultado R$ " << get_Resultado()
              << (get_Resultado() >= 0 ? " (lucro)" : " (prejuizo)")
              << std::endl;
}