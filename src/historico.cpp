#include <iostream>
#include "historico.hpp"

static std::string codificarTextoHistorico(const std::string& texto){
    if(texto.empty()) return "_";
    std::string r = texto;
    for(size_t i=0; i<r.size(); i++){
        if(r[i] == ' ') r[i] = '_';
    }
    return r;
}
static std::string decodificarTextoHistorico(const std::string& texto){
    if(texto == "_") return "";
    std::string r = texto;
    for(size_t i=0; i<r.size(); i++){
        if(r[i] == '_') r[i] = ' ';
    }
    return r;
}

HistoricoSanitario::HistoricoSanitario(){

    capacidadeTotal_ = 5;
    quantidadeAtual_ = 0;
    registros_ = nullptr;

    registros_ = new RegistroSanitario*[capacidadeTotal_];
}

HistoricoSanitario::~HistoricoSanitario(){

    for(int i=0; i<quantidadeAtual_; i++){
        delete registros_[i];
    }

    delete[] registros_;

}

void HistoricoSanitario::aumentarCapacidade(){
    int novaCapacidade = (capacidadeTotal_*2);

    RegistroSanitario** novosRegistros = new RegistroSanitario*[novaCapacidade];

    for(int i=0; i<quantidadeAtual_; i++){
        novosRegistros[i] = registros_[i];
    }

    delete[] registros_;
    registros_ = novosRegistros;
    capacidadeTotal_ = novaCapacidade;
}

void HistoricoSanitario::adicionarRegistro(RegistroSanitario *registro){

    if(quantidadeAtual_ >= capacidadeTotal_){
        aumentarCapacidade();
    }

    registros_[quantidadeAtual_] = registro;
    quantidadeAtual_++;
}

// valida intervalo e carencia antes de registrar
bool HistoricoSanitario::registrarMedicamento(const Medicamento& medicamento, int dia){

    if(podeAplicar(medicamento, dia)){

        int dosesAnteriores = 0;
        for(int i=0; i<quantidadeAtual_; i++){
            if(registros_[i]->get_nomeMedicamento() == medicamento.get_Nome()){
                dosesAnteriores++;
            }
        }

        adicionarRegistro(new RegistroSanitario(medicamento, dia, dosesAnteriores + 1));
        return true;
    }

    return false;
}

int HistoricoSanitario::achaUltimoDia(const std::string& nomeMedicamento) const{
    int ultimoDia = -1;
    for(int i=0; i<quantidadeAtual_; i++){
        if(registros_[i]->get_nomeMedicamento() == nomeMedicamento && registros_[i]->get_DiaAplic() > ultimoDia){
            ultimoDia = registros_[i]->get_DiaAplic();
        }
    }
    return ultimoDia;
}

// reduz a carencia restante
void HistoricoSanitario::avancarDia(){
    for (int i=0; i<quantidadeAtual_; i++){
        registros_[i]->avancarDia();
    }
}

bool HistoricoSanitario::emCarencia() const{
    for (int i=0; i<quantidadeAtual_; i++) {
        if (registros_[i]->emCarencia()) return true;
    }
    return false;
}

// dose unica nao repete; intervalo entre doses e respeitado
bool HistoricoSanitario::podeAplicar(const Medicamento& medicamento, int dia) const{

    if(dia < 0){
        return false;
    }

    int ultimoDia = achaUltimoDia(medicamento.get_Nome());

    if(ultimoDia == -1){
        return true;
    }

    if(medicamento.get_Intervalo() == 0){
        return false;
    }

    return (dia - ultimoDia) >= medicamento.get_Intervalo();
}

int HistoricoSanitario::contarPorCategoria(CategoriaMedicamento categoria) const{
    int total = 0;
    for (int i=0; i<quantidadeAtual_; i++) {
        if (registros_[i]->get_Categoria() == categoria) {
            total++;
        }
    }
    return total;
}

int HistoricoSanitario::contVacinas() const{
    return contarPorCategoria(VACINA);
}

double HistoricoSanitario::get_CustoTotal() const{
    double total = 0;
    for (int i=0; i<quantidadeAtual_; i++){
        total += registros_[i]->get_Custo();
    }
    return total;
}

int HistoricoSanitario::get_QuantidadeAtual() const{
    return quantidadeAtual_;
}

double HistoricoSanitario::get_CustoNoPeriodo(int diaInicial, int diaFinal) const{
    double total = 0;
    for (int i=0; i<quantidadeAtual_; i++){
        if (registros_[i]->get_DiaAplic() >= diaInicial && registros_[i]->get_DiaAplic() <= diaFinal){

            total += registros_[i]->get_Custo();
        }
    }
    return total;
}

int HistoricoSanitario::get_DiasCarenciaRestantes() const{
    int maior = 0;
    for (int i=0; i<quantidadeAtual_; i++){
        if (registros_[i]->get_DiasCarenciaRestantes() >maior){
            maior = registros_[i]->get_DiasCarenciaRestantes();
        }
    }
    return maior;
}

void HistoricoSanitario::exibir() const{
    if (quantidadeAtual_ == 0) {
        std::cout << "Nenhum medicamento registrado." << std::endl;
        return;
    }
    for (int i=0; i<quantidadeAtual_; i++){
        std::cout << registros_[i]->get_nomeMedicamento()
                  << " (" << registros_[i]->get_Tipo() << ")"
                  << " | dose " << registros_[i]->get_NumeroDose()
                  << " | dia " << registros_[i]->get_DiaAplic()
                  << " | custo R$ " << registros_[i]->get_Custo()
                  << " | carencia restante: " << registros_[i]->get_DiasCarenciaRestantes()
                 << " dia(s)" << std::endl;
    }
}

// persistencia dos registros
void HistoricoSanitario::escreverRegistros(std::ostream& out) const{
    for(int i=0; i<quantidadeAtual_; i++){
        const Medicamento& med = registros_[i]->get_Medicamento();
        out << " " << codificarTextoHistorico(med.get_Nome())
            << " " << static_cast<int>(med.get_Categoria())
            << " " << med.get_Intervalo()
            << " " << med.get_custo()
            << " " << med.get_diasCarencia()
            << " " << registros_[i]->get_DiaAplic()
            << " " << registros_[i]->get_NumeroDose()
            << " " << registros_[i]->get_DiasCarenciaRestantes();
    }
}

bool HistoricoSanitario::lerRegistro(std::istream& in){
    std::string nomeLido;
    int categoriaLida, intervaloLido, carenciaTotalLida, diaLido, doseLida, carenciaRestanteLida;
    double custoLido;

    if(!(in >> nomeLido >> categoriaLida >> intervaloLido >> custoLido >> carenciaTotalLida
            >> diaLido >> doseLida >> carenciaRestanteLida)){
        return false;
    }

    if(categoriaLida < VACINA || categoriaLida > OUTRO){
        categoriaLida = OUTRO;
    }

    Medicamento med(decodificarTextoHistorico(nomeLido),
                    static_cast<CategoriaMedicamento>(categoriaLida),
                    intervaloLido, custoLido, carenciaTotalLida);

    adicionarRegistro(new RegistroSanitario(med, diaLido, doseLida, carenciaRestanteLida));
    return true;
}