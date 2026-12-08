#include "areaQuarentena.hpp"

#include <iostream>
#include <iomanip>
#include <stdexcept>

static const double CUSTO_DIARIO_PADRAO = 25.0;

static std::string codificarTextoFicha(const std::string& texto){
    if(texto.empty()) return "_";
    std::string r = texto;
    for(size_t i=0; i<r.size(); i++){
        if(r[i] == ' ') r[i] = '_';
    }
    return r;
}

static std::string decodificarTextoFicha(const std::string& texto){
    if(texto == "_") return "";
    std::string r = texto;
    for(size_t i=0; i<r.size(); i++){
        if(r[i] == '_') r[i] = ' ';
    }
    return r;
}

static double fatorBioseguranca(int nivel){
    if(nivel == 2) return 1.25;
    if(nivel == 3) return 1.5;
    return 1.0;
}

// area de isolamento com custo diario por animal
AreaQuarentena::AreaQuarentena(std::string nome, double hectares, int nivelBioseguranca, std::string crmvResponsavel)
    :Area(nome, "intermediario", hectares), fichas_(nullptr), qtdFichas_(0), nivelBioseguranca_(nivelBioseguranca),
    crmvResponsavel_(crmvResponsavel), custoDiarioIsolamento_(CUSTO_DIARIO_PADRAO){

    if (nivelBioseguranca_ < 1 || nivelBioseguranca_ > 3) throw std::invalid_argument("O nivel de bioseguranca deve ser de 1 a 3!");
    if (crmvResponsavel_.empty()) throw std::invalid_argument("O CRMV do responsavel nao pode ser vazio!");
}

AreaQuarentena::~AreaQuarentena(){
    delete[] fichas_;
}

int AreaQuarentena::buscarFicha(const std::string& idAnimal) const{
    for(int i=0; i<qtdFichas_; i++){
        if(fichas_[i].idAnimal_ == idAnimal){
            return i;
        }
    }
    return -1;
}

void AreaQuarentena::adicionarFicha(const FichaIsolamento& ficha){

    FichaIsolamento* novasFichas = new FichaIsolamento[qtdFichas_ + 1];

    for(int i=0; i<qtdFichas_; i++){
        novasFichas[i] = fichas_[i];
    }

    novasFichas[qtdFichas_] = ficha;

    delete[] fichas_;
    fichas_ = novasFichas;
    qtdFichas_++;
}

void AreaQuarentena::removerFicha(int indice){

    if(indice < 0 || indice >= qtdFichas_){
        throw std::out_of_range("Indice de ficha invalido!");
    }

    if(qtdFichas_ == 1){
        delete[] fichas_;
        fichas_ = nullptr;
        qtdFichas_ = 0;
        return;
    }

    FichaIsolamento* novasFichas = new FichaIsolamento[qtdFichas_ - 1];

    for(int i=0; i<indice; i++){
        novasFichas[i] = fichas_[i];
    }
    for(int i=indice+1; i<qtdFichas_; i++){
        novasFichas[i-1] = fichas_[i];
    }

    delete[] fichas_;
    fichas_ = novasFichas;
    qtdFichas_--;
}

// move o animal e desfaz tudo se a ficha falhar
void AreaQuarentena::entradaEmQuarentena(Animal* a, Area* origem, std::string motivo, int dias, double receitaDiariaPerdida){

    if (a == nullptr) throw std::invalid_argument("Animal invalido para quarentena!");
    if (origem == nullptr) throw std::invalid_argument("Area de origem invalida!");
    if (origem == this) throw std::invalid_argument("O animal ja esta nesta area!");
    if (motivo.empty()) throw std::invalid_argument("Informe o motivo da quarentena!");
    if (dias <= 0) throw std::invalid_argument("Os dias de quarentena devem ser maiores que zero!");
    if (receitaDiariaPerdida < 0.0) throw std::invalid_argument("A receita perdida nao pode ser negativa!");
    if (a->getQuarentena()) throw std::runtime_error("Este animal ja esta em quarentena!");
    if (origem->buscarAnimal(a->getId()) != a) throw std::runtime_error("O animal nao pertence a area de origem informada!");

    FichaIsolamento ficha;
    ficha.idAnimal_ = a->getId();
    ficha.motivo_ = motivo;
    ficha.areaOrigem_ = origem->getNomeArea();
    ficha.diasRestantes_ = dias;
    ficha.receitaPerdidaDiaria_ = receitaDiariaPerdida;

    Animal* extraido = origem->extrairAnimal(ficha.idAnimal_);

    try{
        adicionarAnimal(extraido, true);
    } catch (...) {
        origem->adicionarAnimal(extraido, true);
        throw;
    }

    try{
        adicionarFicha(ficha);
    } catch (...) {
        extrairAnimal(ficha.idAnimal_);
        origem->adicionarAnimal(extraido, true);
        throw;
    }

    extraido->setQuarentena(true);

    std::cout << "Animal --" << ficha.idAnimal_ << "-- enviado para a quarentena " << getNomeArea()
              << " por " << dias << " dia(s). Motivo: " << motivo << std::endl;
}

// reduz os dias restantes de cada ficha
void AreaQuarentena::avancarDia(){

    for(int i=0; i<qtdFichas_; i++){
        if(fichas_[i].diasRestantes_ > 0){
            fichas_[i].diasRestantes_--;
        }
    }

}

bool AreaQuarentena::prontoAlta(std::string idAnimal) const{

    int indice = buscarFicha(idAnimal);

    if(indice == -1){
        return false;
    }

    return fichas_[indice].diasRestantes_ <= 0;
}

// libera o animal apos o prazo de isolamento
Animal* AreaQuarentena::darAlta(std::string idAnimal){

    int indice = buscarFicha(idAnimal);

    if(indice == -1) throw std::runtime_error("Esse animal nao esta em quarentena!");
    if(!prontoAlta(idAnimal)) throw std::runtime_error("O animal ainda nao cumpriu o periodo de quarentena!");

    std::string areaOrigem = fichas_[indice].areaOrigem_;

    Animal* animal = Area::extrairAnimal(idAnimal);

    if(animal == nullptr){
        removerFicha(indice);
        throw std::runtime_error("O animal da ficha nao foi encontrado na area!");
    }

    animal->setQuarentena(false);
    removerFicha(indice);

    std::cout << "Animal --" << idAnimal << "-- recebeu alta e deve voltar para a area " << areaOrigem << std::endl;

    return animal;
}

void AreaQuarentena::removerAnimal(std::string idAnimal){

    int indice = buscarFicha(idAnimal);

    if(indice != -1){
        removerFicha(indice);
    }

    Area::removerAnimal(idAnimal);
}

Animal* AreaQuarentena::extrairAnimal(std::string idAnimal){

    int indice = buscarFicha(idAnimal);

    if(indice != -1){
        removerFicha(indice);
    }

    Animal* animal = Area::extrairAnimal(idAnimal);
    if(animal != nullptr){
        animal->setQuarentena(false);
    }

    return animal;
}

double AreaQuarentena::calculaPrecoHospitalarDiarioAnimal(std::string id){

    if(buscarFicha(id) == -1) throw std::runtime_error("Esse animal nao esta em quarentena!");

    return custoDiarioIsolamento_ * fatorBioseguranca(nivelBioseguranca_);
}

double AreaQuarentena::calculaPrecoHospitalarDiarioTotal(){
    return qtdFichas_ * custoDiarioIsolamento_ * fatorBioseguranca(nivelBioseguranca_);
}

double AreaQuarentena::estimativaPrejuizoIsolamento(){

    double total = 0.0;
    double custoIsolamento = custoDiarioIsolamento_ * fatorBioseguranca(nivelBioseguranca_);

    for(int i=0; i<qtdFichas_; i++){
        total += fichas_[i].diasRestantes_ * (fichas_[i].receitaPerdidaDiaria_ + custoIsolamento);
    }

    return total;
}

double AreaQuarentena::calcularFatorSuperlotacao() const{
    return 1.0;
}

// gasto real mais a receita que o animal deixou de gerar
double AreaQuarentena::custoDiario(double precoLeite, SacaRacao** relatorioRacoes){

    double receitaPerdida = 0.0;

    for(int i=0; i<qtdFichas_; i++){
        receitaPerdida += fichas_[i].receitaPerdidaDiaria_;
    }

    return getGastoDaArea(precoLeite, relatorioRacoes) + receitaPerdida;
}

double AreaQuarentena::getGastoDaArea(double precoLeite, SacaRacao** relatorioRacoes){
    return Area::getGastoDaArea(precoLeite, relatorioRacoes) + getCustoExtraDiario();
}

double AreaQuarentena::getCustoExtraDiario(){
    return calculaPrecoHospitalarDiarioTotal();
}

void AreaQuarentena::listarPacientesNestaQuarentena() const{

    if(qtdFichas_ == 0){
        std::cout << "Nenhum animal em quarentena." << std::endl;
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Quarentena " << nome << " | bioseguranca nivel " << nivelBioseguranca_
              << " | CRMV " << crmvResponsavel_ << std::endl;

    for(int i=0; i<qtdFichas_; i++){
        std::cout << fichas_[i].idAnimal_
                  << " | origem: " << fichas_[i].areaOrigem_
                  << " | motivo: " << fichas_[i].motivo_
                  << " | dias restantes: " << fichas_[i].diasRestantes_
                  << " | receita perdida/dia R$ " << fichas_[i].receitaPerdidaDiaria_ << std::endl;
    }
}

std::string AreaQuarentena::getAreaOrigem(std::string idAnimal) const{

    int indice = buscarFicha(idAnimal);

    if(indice == -1) throw std::runtime_error("Esse animal nao esta em quarentena!");

    return fichas_[indice].areaOrigem_;
}

int AreaQuarentena::getNivelBioseguranca() const{
    return nivelBioseguranca_;
}

std::string AreaQuarentena::getCrmvResponsavel() const{
    return crmvResponsavel_;
}

int AreaQuarentena::getQtdPacientes() const{
    return qtdFichas_;
}

int AreaQuarentena::getDiasRestantes(std::string idAnimal) const{

    int indice = buscarFicha(idAnimal);

    if(indice == -1) throw std::runtime_error("Esse animal nao esta em quarentena!");

    return fichas_[indice].diasRestantes_;
}

void AreaQuarentena::setCustoDiarioIsolamento(double custo){

    if (custo < 0.0) throw std::invalid_argument("O custo diario de isolamento nao pode ser negativo!");

    custoDiarioIsolamento_ = custo;

}

double AreaQuarentena::getCustoDiarioIsolamento() const{
    return custoDiarioIsolamento_;
}

bool AreaQuarentena::possuiFicha(std::string idAnimal) const{
    return buscarFicha(idAnimal) != -1;
}

bool AreaQuarentena::restaurarFicha(std::string idAnimal, std::string motivo, std::string areaOrigem, int dias, double receitaPerdida){

    if(idAnimal.empty()) return false;
    if(buscarFicha(idAnimal) != -1) return false;

    Animal* animal = buscarAnimal(idAnimal);
    if(animal == nullptr) return false;

    if(dias < 0) dias = 0;
    if(receitaPerdida < 0.0) receitaPerdida = 0.0;

    FichaIsolamento ficha;
    ficha.idAnimal_ = idAnimal;
    ficha.motivo_ = motivo;
    ficha.areaOrigem_ = areaOrigem;
    ficha.diasRestantes_ = dias;
    ficha.receitaPerdidaDiaria_ = receitaPerdida;

    adicionarFicha(ficha);
    animal->setQuarentena(true);
    return true;
}

// formato: id motivo area origem dias e receita perdida
void AreaQuarentena::escreverFichas(std::ostream& out) const{

    for(int i=0; i<qtdFichas_; i++){
        out << " " << codificarTextoFicha(fichas_[i].idAnimal_)
            << " " << codificarTextoFicha(fichas_[i].motivo_)
            << " " << codificarTextoFicha(fichas_[i].areaOrigem_)
            << " " << fichas_[i].diasRestantes_
            << " " << fichas_[i].receitaPerdidaDiaria_;
    }
}

bool AreaQuarentena::lerFicha(std::istream& in){

    std::string idLido, motivoLido, origemLida;
    int dias;
    double receita;

    if(!(in >> idLido >> motivoLido >> origemLida >> dias >> receita)){
        return false;
    }

    restaurarFicha(decodificarTextoFicha(idLido), decodificarTextoFicha(motivoLido), decodificarTextoFicha(origemLida), dias, receita);
    return true;
}