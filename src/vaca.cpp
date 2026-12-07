#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cstdio>
#include "vaca.hpp"

namespace {
    const int IDADE_FIM_CRESCIMENTO = 24;
    const double GANHO_DIARIO_JOVEM = 0.5;
    const double PESO_MAXIMO_VACA = 550.0;
    const int IDADE_MINIMA_REPRODUCAO = 15;   // meses
    const int DIAS_GESTACAO = 285;            // duracao media da gestacao bovina
    const int DURACAO_LACTACAO = 305;         // lactacao padrao: depois disso a vaca seca
    const int DIAS_SECAGEM_ANTES_PARTO = 60;  // seca 60 dias antes do parto, mesmo que a lactacao nao tenha acabado
    const int ESPERA_POS_PARTO = 60;          // descanso apos o parto antes de nova cobertura
}

Vaca::Vaca(std::string id, double p, int iM, int qtdF, int qtdV, std::string* filhosIniciais)
: Animal(id, 'F', p, iM, qtdF, qtdV, filhosIniciais), producaoLeiteDia(0.0), ultimaProducaoLeiteDia(0.0), emLactacao(false), prenha(false),
  diasGestacao(0), diasLactacao(0), diasDesdeParto(-1) {}

Vaca::Vaca() : Animal(), producaoLeiteDia(0.0), ultimaProducaoLeiteDia(0.0), emLactacao(false), prenha(false),
  diasGestacao(0), diasLactacao(0), diasDesdeParto(-1) {
    sexo = 'F';
}

Vaca::~Vaca(){}

//gets
double Vaca:: getProducaoLeiteDia()const {return producaoLeiteDia;}
double Vaca:: getUltimaProducaoLeiteDia()const {return ultimaProducaoLeiteDia;}
bool Vaca:: getEmLactacao()const {return emLactacao;}
std::string Vaca::getTipo() const {return "vaca";}
std::string Vaca::getIdTouroPai() const {return idTouroPai;}
bool Vaca::podeSerPromovido() const {return false;}
bool Vaca::getPrenha()const {return prenha;}
int Vaca::getDiasGestacao()const {return diasGestacao;}
int Vaca::getDiasLactacao()const {return diasLactacao;}
int Vaca::getDiasDesdeParto()const {return diasDesdeParto;}

bool Vaca::prontaParaParir()const {
    return prenha && diasGestacao >= DIAS_GESTACAO;
}

bool Vaca::aptaParaCobertura()const {
    if (prenha || EmQuarentena || idadeMeses < IDADE_MINIMA_REPRODUCAO) return false;
    return diasDesdeParto < 0 || diasDesdeParto >= ESPERA_POS_PARTO;
}

// so a vaca jovem (< 24 meses) ainda engorda; adulta mantem o peso.
// ciclo: a gestacao conta os dias ate o parto; a lactacao seca aos 305 dias ou 60 dias antes do proximo parto
void Vaca::avancarUmDia(bool completouMes) {
    if (idadeMeses < IDADE_FIM_CRESCIMENTO) {
        ganharPeso(GANHO_DIARIO_JOVEM, PESO_MAXIMO_VACA);
    }
    if (prenha) {
        diasGestacao++;
    }
    if (diasDesdeParto >= 0) {
        diasDesdeParto++;
    }
    if (emLactacao) {
        diasLactacao++;
        const bool fimDaLactacao = diasLactacao >= DURACAO_LACTACAO;
        const bool pertoDoParto = prenha && diasGestacao >= DIAS_GESTACAO - DIAS_SECAGEM_ANTES_PARTO;
        if (fimDaLactacao || pertoDoParto) {
            setEmLactacao(false); // secagem: guarda a ultima producao para o score
        }
    }
    Animal::avancarUmDia(completouMes);
}

// producao de leite em relacao a referencia de 20 L/dia (usa ultima producao conhecida quando seca)
bool Vaca::obterRazaoProducao(double& razao) const {
    double producaoRef = (emLactacao && producaoLeiteDia > 0.0) ? producaoLeiteDia : ultimaProducaoLeiteDia;
    if (producaoRef <= 0.0) return false;
    razao = producaoRef / 20.0;
    return true;
}
//sets
void Vaca::setProducaoLeiteDia(double p) {
    if (p < 0.0) throw std::invalid_argument("A producao de leite nao pode ser negativa!");
    producaoLeiteDia = p;
    if (p > 0.0) {
        ultimaProducaoLeiteDia = p;
    }
}

void Vaca::setEmLactacao(bool l) {
    if (l && !emLactacao) {
        diasLactacao = 0; // comeca uma lactacao nova
    }
    if (!l) {
        diasLactacao = 0;
    }
    emLactacao = l;
    if (emLactacao) {
        if (producaoLeiteDia <= 0.0) {
            producaoLeiteDia = (ultimaProducaoLeiteDia > 0.0) ? ultimaProducaoLeiteDia : 15.0; // producao media base em litros/dia
        }
        if (producaoLeiteDia > 0.0) {
            ultimaProducaoLeiteDia = producaoLeiteDia;
        }
    } else {
        if (producaoLeiteDia > 0.0) {
            ultimaProducaoLeiteDia = producaoLeiteDia;
        }
        producaoLeiteDia = 0.0;
    }
}

double Vaca::calcularGastoDiario([[maybe_unused]] double precoLeite, SacaRacao** relatorioRacao) {
    if (relatorioRacao == nullptr) return 0.0;
    double precoRacao = 0.0;
    for (int i = 0; i < 3; i++) {
        if (relatorioRacao[i] != nullptr && relatorioRacao[i]->name == "Racao Avulsa") {
            precoRacao = relatorioRacao[i]->preco;
            break;
        }
    }
    return calcularSacosDiarios(relatorioRacao) * precoRacao;
}

double Vaca::calcularReceitaDiaria(double valorMercado) {
    if (emLactacao && !EmQuarentena && !emCarencia()) {
        return producaoLeiteDia * valorMercado;
    }
    return 0.0;
}

double Vaca::calcularValorVendaSugerido(double precoArroba, double precoLeite) {
    if (precoArroba < 0.0 || precoLeite < 0.0) {
        throw std::invalid_argument("Cotacoes de venda da vaca nao podem ser negativas!");
    }
    double valorCarne = (peso / 30.0) * precoArroba;
    double producaoRef = (emLactacao && producaoLeiteDia > 0.0) ? producaoLeiteDia : ultimaProducaoLeiteDia;
    double bonusLeite = producaoRef * precoLeite * 90.0;
    double fatorPrenhez = prenha ? 1.10 : 1.0;

    valorVendaSugerido = (valorCarne + bonusLeite) * fatorPrenhez * getFatorPrecoGenetico();
    return valorVendaSugerido;
}

std::string Vaca::getTipoRacao() const {
    return "Racao Avulsa";
}

double Vaca::calcularSacosDiarios(SacaRacao** relatorioRacao) const {
    if (relatorioRacao == nullptr) return 0.0;
    double pesoSaco = 0.0;
    for (int i = 0; i < 3; i++) {
        if (relatorioRacao[i] != nullptr && relatorioRacao[i]->name == "Racao Avulsa") {
            pesoSaco = relatorioRacao[i]->peso;
            break;
        }
    }
    if (pesoSaco <= 0.0) return 0.0;

    if (emLactacao) { // vacas em lactacao tem consumo por kilo corporal mais elevado
        return (peso * 0.028) / pesoSaco;
    }
    return (peso * 0.022) / pesoSaco;
}

bool Vaca::emprenhar(Touro* macho) {
    if (macho == nullptr) throw std::invalid_argument("Touro invalido!");
    if (EmQuarentena || macho->getQuarentena()) throw std::runtime_error("Animal em quarentena nao pode reproduzir!");
    if (prenha) throw std::runtime_error("Esta vaca ja esta prenha!");
    if (idadeMeses < 15) throw std::runtime_error("A vaca ainda nao atingiu a idade minima para reproducao (15 meses).");

    if ((!idPai.empty() && idPai == macho->getPai()) ||
        (!idMae.empty() && idMae == macho->getMae()) ||
        idPai == macho->getId() || macho->getMae() == _id) {
        throw std::runtime_error("Cobertura bloqueada: parentesco proximo detectado!");
    }

    macho->calcularScoreBase();
    prenha = true;
    diasGestacao = 0;
    idTouroPai = macho->getId();
    return true;
}

std::string Vaca::parir() {
    if (!prenha) throw std::runtime_error("Esta vaca nao esta prenha!");
    prenha = false;
    diasGestacao = 0;
    diasDesdeParto = 0;
    std::string PaiRegistrado = idTouroPai;
    idTouroPai = "";
    setEmLactacao(false); // o parto sempre abre uma lactacao NOVA (zera o contador)
    setEmLactacao(true);
    return PaiRegistrado;
}

void Vaca::escreverCampos(std::ostream& out) const {
    out << " " << producaoLeiteDia << " " << emLactacao << " " << prenha << " " << formatarTextoSalvar(idTouroPai)
        << " " << ultimaProducaoLeiteDia << " " << diasGestacao << " " << diasLactacao << " " << diasDesdeParto << "\n";
}

// o resto da linha pode ter so a ultima producao (formato antigo) ou nada (formato mais antigo ainda)
void Vaca::lerContadoresOpcionais(std::istream& resto) {
    if (!(resto >> ultimaProducaoLeiteDia)) {
        ultimaProducaoLeiteDia = emLactacao ? producaoLeiteDia : 0.0;
        return;
    }
    if (!(resto >> diasGestacao >> diasLactacao >> diasDesdeParto)) {
        diasGestacao = 0;   // arquivo sem o ciclo reprodutivo: a contagem recomeca agora
        diasLactacao = 0;
        diasDesdeParto = -1;
    }
}

void Vaca::escreverLinhaArquivo(std::ofstream& out) const {
    escreverBase(out);
    escreverCampos(out);
}

void Vaca::salvarEmArquivo() {
    if(_id.empty()) throw std::invalid_argument("ID da vaca invalido!");
    std::filesystem::create_directories("./data");
    std::ifstream leitura("./data/vacas.txt");
    std::ofstream temp("./data/vacas_temp.txt");
    if(!temp.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario de vacas.");
    }

    bool vacaAtualizada = false;

    try {
        if(leitura.is_open()) {
            Vaca aux;
            while(aux.carregarBase(leitura) &&
                  (leitura >> aux.producaoLeiteDia >> aux.emLactacao >> aux.prenha >> aux.idTouroPai)) {
                aux.idTouroPai = formatarTextoCarregar(aux.idTouroPai);
                std::string restoLinha;
                std::getline(leitura, restoLinha);
                std::istringstream issResto(restoLinha);
                aux.lerContadoresOpcionais(issResto);
                if(aux._id == _id) {
                    escreverBase(temp);
                    escreverCampos(temp);
                    vacaAtualizada = true;
                } else {
                    aux.escreverBase(temp);
                    aux.escreverCampos(temp);
                }
            }
            leitura.close();
        }

        if(!vacaAtualizada) {
            escreverBase(temp);
            escreverCampos(temp);
        }
    } catch (...) {
        if(leitura.is_open()) leitura.close();
        temp.close();
        std::remove("./data/vacas_temp.txt");
        throw;
    }

    temp.close();
    std::remove("./data/vacas.txt");
    std::rename("./data/vacas_temp.txt", "./data/vacas.txt");
}

Vaca* Vaca::carregarProximo(std::ifstream& arquivo) {
    Vaca* vacaCarregada = new Vaca();
    try {
        if (!vacaCarregada->carregarBase(arquivo)) {
            delete vacaCarregada;
            return nullptr;
        }
        std::string idTouroLido;
        if (!(arquivo >> vacaCarregada->producaoLeiteDia
                     >> vacaCarregada->emLactacao
                     >> vacaCarregada->prenha
                     >> idTouroLido)) {
            delete vacaCarregada;
            return nullptr;
        }

        vacaCarregada->idTouroPai = vacaCarregada->formatarTextoCarregar(idTouroLido);
        std::string restoLinha;
        std::getline(arquivo, restoLinha);
        std::istringstream issResto(restoLinha);
        vacaCarregada->lerContadoresOpcionais(issResto);
        return vacaCarregada;
    } catch (...) {
        delete vacaCarregada;
        throw;
    }
}

Vaca* Vaca::carregarVaca(std::string id) {
    if(id.empty()) throw std::invalid_argument("ID invalido para carregar vaca!");

    std::ifstream arquivo("./data/vacas.txt");
    if(!arquivo.is_open()) return nullptr;

    try {
        while(Vaca* vacaCarregada = carregarProximo(arquivo)) {
            if(vacaCarregada->_id == id) {
                arquivo.close();
                return vacaCarregada;
            }
            delete vacaCarregada;
        }
    } catch (...) {
        arquivo.close();
        throw;
    }

    arquivo.close();
    return nullptr;
}

void Vaca::imprimirFichaParcial() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "===Animal:" << getTipo() << "\n"
    << "ID:" << _id << "\nSexo:" << sexo << "\nPeso:" << peso
    << "\nIdade:" << idadeMeses << "\nQtd filhos:" << qtdFilhos
    << "\nScore genetico:" << scoreGenetico
    << "\nValor venda sugerido: R$ " << valorVendaSugerido
    << "\nEm Lactacao:";
    (emLactacao) ? std::cout << "SIM" : std::cout << "NAO";
    std::cout << "\n";
}