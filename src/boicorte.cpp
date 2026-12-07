#include <iostream>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include "boicorte.hpp"

namespace {
    const double PESO_MAXIMO_BOICORTE = 700.0;
    const double GANHO_DIARIO_ENGORDA = 1.4;
    const double GANHO_DIARIO_NORMAL = 0.7;
    const double PESO_ABATE_PADRAO = 600.0; // usado quando o usuario nao definiu uma meta de abate
}

Boicorte::Boicorte(std::string id, double p, int iM, int qtdF, int qtdV)
: Animal(id, 'M', p, iM, qtdF, qtdV), rendimentoCarcaca(0.50), metaAbatePeso(0.0), faseEngorda(false) {}

Boicorte::Boicorte() : Animal(), rendimentoCarcaca(0.50), metaAbatePeso(0.0), faseEngorda(false) {
    sexo = 'M';
}
Boicorte::~Boicorte() {}

//gets
double Boicorte::getrendimentoCarcaca() const { return rendimentoCarcaca; }
double Boicorte::getmetaAbatePeso() const { return metaAbatePeso; }
bool Boicorte::getFaseEngorda() const { return faseEngorda; }
std::string Boicorte::getTipo() const { return "boicorte"; }
bool Boicorte::podeSerPromovido() const { return false; }

// na fase de engorda o boi ganha o dobro por dia; o teto e 700 kg
void Boicorte::avancarUmDia(bool completouMes) {
    ganharPeso(faseEngorda ? GANHO_DIARIO_ENGORDA : GANHO_DIARIO_NORMAL, PESO_MAXIMO_BOICORTE);
    Animal::avancarUmDia(completouMes);
}

// atingiu a meta definida pelo usuario (ou o peso padrao de abate, se nao houver meta)
bool Boicorte::prontoAbate() const {
    double meta = (metaAbatePeso > 0.0) ? metaAbatePeso : PESO_ABATE_PADRAO;
    return peso >= meta;
}

// rendimento de carcaca em relacao a referencia de 52%
bool Boicorte::obterRazaoProducao(double& razao) const {
    if (rendimentoCarcaca <= 0.0) return false;
    razao = rendimentoCarcaca / 0.52;
    return true;
}
//sets
void Boicorte::setrendimentoCarcaca(double r) {
    if (r < 0.0) throw std::invalid_argument("O rendimento de carcaca nao pode ser negativo!");
    if (r > 1.0 && r <= 100.0) {
        rendimentoCarcaca = r / 100.0; 
    } else if (r <= 1.0) {
        rendimentoCarcaca = r;
    } else {
        throw std::invalid_argument("Rendimento de carcaca invalido!");
    }
}

void Boicorte::setmetaAbatePeso(double m) {
    if (m < 0.0) throw std::invalid_argument("A meta de peso para abate nao pode ser negativa!");
    metaAbatePeso = m;
}

void Boicorte::setFaseEngorda(bool f) {
    faseEngorda = f;
}

std::string Boicorte::getTipoRacao() const {
    if (faseEngorda) {
        return "Racao Engorda";
    }
    return "Racao Avulsa";
}

double Boicorte::calcularSacosDiarios(SacaRacao** relatorioRacao) const {
    if (relatorioRacao == nullptr) return 0.0;
    std::string tipo = getTipoRacao();
    double pesoSaco = 0.0;
    for (int i = 0; i < 3; i++) {
        if (relatorioRacao[i] != nullptr && relatorioRacao[i]->name == tipo) {
            pesoSaco = relatorioRacao[i]->peso;
            break;
        }
    }
    if (pesoSaco <= 0.0) return 0.0;

    if (faseEngorda) {
        return (peso * 0.026) / pesoSaco;
    }
    return (peso * 0.021) / pesoSaco;
}

double Boicorte::calcularGastoDiario([[maybe_unused]] double precoLeite, SacaRacao** relatorioRacao) {
    if (relatorioRacao == nullptr) return 0.0;
    std::string tipo = getTipoRacao();
    double precoRacao = 0.0;
    for (int i = 0; i < 3; i++) {
        if (relatorioRacao[i] != nullptr && relatorioRacao[i]->name == tipo) {
            precoRacao = relatorioRacao[i]->preco;
            break;
        }
    }
    return calcularSacosDiarios(relatorioRacao) * precoRacao;
}

double Boicorte::calcularReceitaDiaria(double valorMercado) { //precoLeite alias precoArroba
    if (EmQuarentena) return 0.0;
    if (peso >= PESO_MAXIMO_BOICORTE) return 0.0; // no teto nao engorda mais, entao nao valoriza
    if(faseEngorda){
        return ((rendimentoCarcaca*1.4)/15) * valorMercado;
    }
    return ((rendimentoCarcaca*0.7)/15) * valorMercado;
}

double Boicorte::calcularValorVendaSugerido(double precoArroba, [[maybe_unused]] double precoLeite) {
    if (precoArroba < 0.0) {
        throw std::invalid_argument("O preco da arroba nao pode ser negativo!");
    }
    double arrobas = (peso * rendimentoCarcaca) / 15.0;
    double fatorEngorda = faseEngorda ? 1.05 : 1.0;
    valorVendaSugerido = arrobas * precoArroba * fatorEngorda * getFatorPrecoGenetico();
    return valorVendaSugerido;
}

void Boicorte::escreverLinhaArquivo(std::ofstream& out) const {
    escreverBase(out);
    out << " " << rendimentoCarcaca << " " << metaAbatePeso << " " << faseEngorda << "\n";
}

void Boicorte::salvarEmArquivo() {
    if(_id.empty()) throw std::invalid_argument("ID do boi de corte invalido!");
    std::filesystem::create_directories("./data");
    std::ifstream leitura("./data/boicortes.txt");
    std::ofstream temp("./data/boicortes_temp.txt");
    if(!temp.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario de bois de corte.");
    }

    bool boiAtualizado = false;

    try {
        if(leitura.is_open()) {
            Boicorte aux;
            while(aux.carregarBase(leitura) &&
                  (leitura >> aux.rendimentoCarcaca >> aux.metaAbatePeso >> aux.faseEngorda)) {
                if(aux._id == _id) {
                    escreverBase(temp);
                    temp << " " << rendimentoCarcaca << " " << metaAbatePeso << " " << faseEngorda << "\n";
                    boiAtualizado = true;
                } else {
                    aux.escreverBase(temp);
                    temp << " " << aux.rendimentoCarcaca << " " << aux.metaAbatePeso << " " << aux.faseEngorda << "\n";
                }
            }
            leitura.close();
        }

        if(!boiAtualizado) {
            escreverBase(temp);
            temp << " " << rendimentoCarcaca << " " << metaAbatePeso << " " << faseEngorda << "\n";
        }
    } catch (...) {
        if(leitura.is_open()) leitura.close();
        temp.close();
        std::remove("./data/boicortes_temp.txt");
        throw;
    }

    temp.close();
    std::remove("./data/boicortes.txt");
    std::rename("./data/boicortes_temp.txt", "./data/boicortes.txt");
}

Boicorte* Boicorte::carregarProximo(std::ifstream& arquivo) {
    Boicorte* boiCarregado = new Boicorte();
    try {
        if (!boiCarregado->carregarBase(arquivo) ||
            !(arquivo >> boiCarregado->rendimentoCarcaca >> boiCarregado->metaAbatePeso >> boiCarregado->faseEngorda)) {
            delete boiCarregado;
            return nullptr;
        }
        return boiCarregado;
    } catch (...) {
        delete boiCarregado;
        throw;
    }
}

Boicorte* Boicorte::carregarBoicorte(std::string id) {
    if(id.empty()) throw std::invalid_argument("ID invalido para carregar boi de corte!");

    std::ifstream arquivo("./data/boicortes.txt");
    if(!arquivo.is_open()) {
        return nullptr;
    }

    try {
        while(Boicorte* boiCarregado = carregarProximo(arquivo)) {
            if(boiCarregado->_id == id) {
                arquivo.close();
                return boiCarregado;
            }
            delete boiCarregado;
        }
    } catch (...) {
        arquivo.close();
        throw;
    }

    arquivo.close();
    return nullptr;
}

void Boicorte::imprimirFichaParcial() const{
    std::cout << std::fixed << std::setprecision(2);
    std :: cout << "===Animal:" << getTipo() << "\n"
    << "ID:" << _id << "\nSexo:" << sexo << "\nPeso:" << peso
    << "\nIdade:" << idadeMeses << "\nQtd filhos:" << qtdFilhos
    << "\nScore genetico:" << scoreGenetico
    << "\nValor venda sugerido: R$ " << valorVendaSugerido
    << "\nFase de engorda:";
    (faseEngorda) ? std::cout << "SIM" : std::cout <<"NAO";
    std::cout <<"\n";
}