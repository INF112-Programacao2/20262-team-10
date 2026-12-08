#include <iostream>
#include <stdexcept>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cctype>
#include <limits>
#include <algorithm>
#include <memory>
#include "area.hpp"
#include "farm.hpp"
#include "animal.hpp"
#include "boicorte.hpp"
#include "touro.hpp"
#include "bezerro.hpp"
#include "vaca.hpp"
#include "user.hpp"
#include "sacaRacao.hpp"

static std::string normalizarEValidarEstadoPasto(std::string estado) {
    size_t inicio = 0;
    while (inicio < estado.size() && std::isspace(static_cast<unsigned char>(estado[inicio]))) inicio++;
    size_t fim = estado.size();
    while (fim > inicio && std::isspace(static_cast<unsigned char>(estado[fim - 1]))) fim--;
    estado = estado.substr(inicio, fim - inicio);

    for (size_t i = 0; i < estado.size(); i++) {
        estado[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(estado[i])));
    }

    if (estado != "seco" && estado != "ruim" && estado != "intermediario" &&
        estado != "bom" && estado != "muito bom") {
        throw std::invalid_argument("Estado de pasto invalido! Use: seco, ruim, intermediario, bom ou muito bom.");
    }
    return estado;
}

Area::Area(string n, string estado, double a) {
    if (a <= 0) {
        throw std::runtime_error("A area deve ser maior que zero.");
    }
    estadoPasto = normalizarEValidarEstadoPasto(estado);
    nome = n;
    area = a;
    qtdAtualDeAnimais = 0;
    pontosDesgastePasto = 0.0;
    rebanho = new Animal*[1];
    rebanho[0] = nullptr;
    atualizarCapacidadeMaxima();
}

Area::~Area() {
    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        delete rebanho[i];
    }
    delete[] rebanho;
}

static std::string formatarTextoAreaSalvar(std::string texto) {
    std::string formatado = texto.empty() ? "_" : texto;
    for (size_t i = 0; i < formatado.length(); i++) {
        if (formatado[i] == ' ') formatado[i] = '_';
    }
    return formatado;
}

// remove varios animais do arquivo em uma leitura so
void Area::removerAnimaisDoArquivo(const std::string& tipo, const std::string* ids, int qtd) {
    if (ids == nullptr || qtd <= 0) return;
    std::string caminho;
    if (tipo == "vaca") caminho = "./data/vacas.txt";
    else if (tipo == "touro") caminho = "./data/touros.txt";
    else if (tipo == "boicorte") caminho = "./data/boicortes.txt";
    else if (tipo == "bezerro") caminho = "./data/bezerros.txt";
    else return;

    std::ifstream leitura(caminho);
    if (!leitura.is_open()) return;

    std::unique_ptr<std::string[]> idsFormatados(new std::string[qtd]);
    for (int i = 0; i < qtd; i++) {
        idsFormatados[i] = formatarTextoAreaSalvar(ids[i]);
    }
    std::sort(idsFormatados.get(), idsFormatados.get() + qtd);

    std::string caminhoTemp = caminho + ".tmp";
    std::ofstream temp(caminhoTemp);
    if (!temp.is_open()) {
        leitura.close();
        return;
    }

    std::string linha;
    while (std::getline(leitura, linha)) {
        std::istringstream iss(linha);
        std::string idLido;
        if ((iss >> idLido) && !std::binary_search(idsFormatados.get(), idsFormatados.get() + qtd, idLido)) {
            temp << linha << "\n";
        }
    }

    leitura.close();
    temp.close();
    std::remove(caminho.c_str());
    std::rename(caminhoTemp.c_str(), caminho.c_str());
}

static void removerAnimalDoArquivo(const std::string& tipo, const std::string& id) {
    Area::removerAnimaisDoArquivo(tipo, &id, 1);
}

void Area::atualizarCapacidadeMaxima() {
    double cabecasPorHectare = 2.0;
    if (estadoPasto == "seco") cabecasPorHectare = 0.5;
    else if (estadoPasto == "ruim") cabecasPorHectare = 1.0;
    else if (estadoPasto == "intermediario") cabecasPorHectare = 2.0;
    else if (estadoPasto == "bom") cabecasPorHectare = 3.0;
    else if (estadoPasto == "muito bom") cabecasPorHectare = 4.0;

    capacidadeMaxima = static_cast<int>(area * cabecasPorHectare);
    if (capacidadeMaxima < 1) {
        capacidadeMaxima = 1;
    }
}

double Area::calcularLotacaoArea() const {
    if (capacidadeMaxima <= 0) {
        return 0.0;
    }
    return (qtdAtualDeAnimais * 100.0) / capacidadeMaxima;
}

double Area::calcularFatorSuperlotacao() const {
    static const double FATOR_MAXIMO_SUPERLOTACAO = 2.0;
    double lotacao = calcularLotacaoArea();
    if (lotacao <= 100.0) {
        return 1.0;
    }
    double fator = lotacao / 100.0;
    return (fator > FATOR_MAXIMO_SUPERLOTACAO) ? FATOR_MAXIMO_SUPERLOTACAO : fator;
}

namespace {
    // 60 pontos de desgaste rebaixam o pasto um nivel
    const double PONTOS_PARA_DEGRADAR = 60.0;
    const double FATOR_MAXIMO_DESGASTE = 3.0;
    const char* const NIVEIS_PASTO[] = {"seco", "ruim", "intermediario", "bom", "muito bom"};
    const int QTD_NIVEIS_PASTO = 5;
}

// lotacao acima de 100% desgasta; abaixo, o pasto descansa
bool Area::atualizarDesgastePastoDia() {
    const double lotacao = calcularLotacaoArea();
    if (lotacao > 100.0) {
        const double fator = lotacao / 100.0;
        pontosDesgastePasto += (fator > FATOR_MAXIMO_DESGASTE) ? FATOR_MAXIMO_DESGASTE : fator;
    } else if (pontosDesgastePasto > 0.0) {
        pontosDesgastePasto = (pontosDesgastePasto > 1.0) ? pontosDesgastePasto - 1.0 : 0.0;
    }
    if (pontosDesgastePasto < PONTOS_PARA_DEGRADAR) {
        return false;
    }
    pontosDesgastePasto = 0.0;
    for (int i = 1; i < QTD_NIVEIS_PASTO; i++) {
        if (estadoPasto == NIVEIS_PASTO[i]) {
            estadoPasto = NIVEIS_PASTO[i - 1];
            atualizarCapacidadeMaxima();
            return true;
        }
    }
    return false;
}

void Area::adicionarAnimal(Animal* a, bool silencioso) {
    if (a == nullptr) {
        throw std::runtime_error("Nao e possivel adicionar um animal nulo.");
    }

    if (buscarAnimal(a->getId()) != nullptr) {
        throw std::runtime_error("Ja existe um animal com este ID nesta area.");
    }

    Animal** rebanhoNovaAlocacao = new Animal*[qtdAtualDeAnimais + 1];

    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        rebanhoNovaAlocacao[i] = rebanho[i];
    }

    rebanhoNovaAlocacao[qtdAtualDeAnimais] = a;
    qtdAtualDeAnimais++;

    delete[] rebanho;
    rebanho = rebanhoNovaAlocacao;

    if (!silencioso) {
        std::cout << "Animal de indice --" << a->getId() << "-- foi adicionado com sucesso!" << std::endl;
        std::cout << "A quantidade atual de animais e de: " << qtdAtualDeAnimais << std::endl;

        if (qtdAtualDeAnimais >= capacidadeMaxima) {
            std::cout << "Atencao, verifique a lotacao atual do pasto, ela e atualmente de: " << calcularLotacaoArea() << "%" << std::endl;
        }
    }
}

void Area::escreverNoArquivo(std::ofstream& out, std::string idDono, std::string nomeFazenda) {
    out << formatarTextoAreaSalvar(idDono) << " "
        << formatarTextoAreaSalvar(nomeFazenda) << " "
        << formatarTextoAreaSalvar(nome) << " "
        << formatarTextoAreaSalvar(estadoPasto) << " "
        << area << " "
        << qtdAtualDeAnimais;

    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        if (rebanho[i] != nullptr) {
            out << " " << formatarTextoAreaSalvar(rebanho[i]->getTipo())
                << " " << formatarTextoAreaSalvar(rebanho[i]->getId());
        }
    }
    out << "\n";
}

void Area::removerAnimal(string idAnimal) {
    Animal* animalParaAbate = extrairAnimal(idAnimal);

    if (animalParaAbate == nullptr) {
        std::cout << "Erro: Animal nao encontrado no rebanho." << std::endl;
        return;
    }

    removerAnimalDoArquivo(animalParaAbate->getTipo(), animalParaAbate->getId());
    delete animalParaAbate;
    std::cout << "Animal removido e deletado com sucesso!" << std::endl;
}

// promove bezerros e atualiza os arquivos em lote
int Area::promoverAnimal(bool confirmar, bool silencioso) {
    std::ostream semSaida(nullptr);
    std::ostream& saida = silencioso ? semSaida : std::cout;
    if (rebanho == nullptr) throw std::runtime_error("Rebanho da area nao foi alocado!");

    int promovidos = 0;
    std::unique_ptr<std::string[]> promovidosIds(new std::string[qtdAtualDeAnimais > 0 ? qtdAtualDeAnimais : 1]);

    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        if (rebanho[i] == nullptr)
            continue;

        if (rebanho[i]->podeSerPromovido() && rebanho[i]->getTipo() == "bezerro") {
            saida << "O animal " << rebanho[i]->getId() << " ja esta na idade apropriada para promocao.\n";
            Bezerro* bezSugestao = dynamic_cast<Bezerro*>(rebanho[i]);
            std::string destino = (bezSugestao != nullptr)
                ? bezSugestao->recomendarDestinoMaturidade()
                : ((rebanho[i]->getScoreGenetico() >= 60.0) ? "touro" : "boicorte");

            saida << "Score genetico: " << rebanho[i]->getScoreGenetico()
                      << " | destino sugerido: " << destino << "\n";
            string resposta = "Y";
            if (confirmar) {
                saida << "Gostaria de realizar a promocao [Y/N]? ";
                std::cin >> resposta;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }

            if (resposta == "Y" || resposta == "y") {
                if (rebanho[i]->getSexo() == 'M') {
                    if (destino == "touro") {
                        Touro* t = new Touro(rebanho[i]->getId(),
                            rebanho[i]->getPeso(), rebanho[i]->getIdadeMeses(), 0, rebanho[i]->getQtdvacinas(), nullptr, 0.0);
                        t->copiarEstadoParaPromocao(*rebanho[i]);
                        t->transferirHistoricoDe(*rebanho[i]);

                        promovidosIds[promovidos] = rebanho[i]->getId();
                        delete rebanho[i];
                        rebanho[i] = t;
                        promovidos++;
                        saida << "Bezerro promovido a touro com sucesso!\n";
                    } else {
                        Boicorte* b = new Boicorte(rebanho[i]->getId(),
                            rebanho[i]->getPeso(), rebanho[i]->getIdadeMeses(), 0, rebanho[i]->getQtdvacinas());
                        b->copiarEstadoParaPromocao(*rebanho[i]);
                        b->transferirHistoricoDe(*rebanho[i]);

                        promovidosIds[promovidos] = rebanho[i]->getId();
                        delete rebanho[i];
                        rebanho[i] = b;
                        promovidos++;
                        saida << "Bezerro promovido a boi de corte com sucesso!\n";
                    }
                } else if (rebanho[i]->getSexo() == 'F') {
                    Vaca* v = new Vaca(rebanho[i]->getId(),
                        rebanho[i]->getPeso(), rebanho[i]->getIdadeMeses(), 0, rebanho[i]->getQtdvacinas(), nullptr);
                    v->copiarEstadoParaPromocao(*rebanho[i]);
                    v->transferirHistoricoDe(*rebanho[i]);

                    promovidosIds[promovidos] = rebanho[i]->getId();
                    delete rebanho[i];
                    rebanho[i] = v;
                    promovidos++;
                    saida << "Bezerro promovido a vaca com sucesso!\n";
                }
            }
        }
    }

    removerAnimaisDoArquivo("bezerro", promovidosIds.get(), promovidos);
    return promovidos;
}

ContagemRebanho Area::getContagemPorTipo() const {
    ContagemRebanho contagem;
    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        if (rebanho[i] == nullptr) continue;

        std::string tipo = rebanho[i]->getTipo();
        if (tipo == "vaca") contagem.vacas++;
        else if (tipo == "touro") contagem.touros++;
        else if (tipo == "boicorte") contagem.boisCorte++;
        else if (tipo == "bezerro") contagem.bezerros++;
    }
    return contagem;
}

void Area::listarAnimais() const {
    if (qtdAtualDeAnimais == 0) {
        std::cout << "Nenhum animal nesta area.\n";
        return;
    }

    ContagemRebanho c = getContagemPorTipo();
    std::cout << "Total na area: " << qtdAtualDeAnimais
              << " (Vacas: " << c.vacas
              << " | Touros: " << c.touros
              << " | Bois de corte: " << c.boisCorte
              << " | Bezerros: " << c.bezerros << ")\n\n";

    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        if (rebanho[i] != nullptr) {
            rebanho[i]->imprimirFichaParcial();
        }
    }
}

Animal* Area::extrairAnimal(string idAnimal) {
    int indexAnimalRemovido = -1;
    Animal* animalExtraido = nullptr;

    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        if (rebanho[i] != nullptr && rebanho[i]->getId() == idAnimal) {
            indexAnimalRemovido = i;
            animalExtraido = rebanho[i];
            break;
        }
    }

    if (indexAnimalRemovido == -1) {
        return nullptr;
    }

    int novoTamanho = (qtdAtualDeAnimais - 1 > 0) ? (qtdAtualDeAnimais - 1) : 1;
    Animal** rebanhoNovaAlocacao = new Animal*[novoTamanho];
    rebanhoNovaAlocacao[0] = nullptr;

    for (int i = 0; i < indexAnimalRemovido; i++) {
        rebanhoNovaAlocacao[i] = rebanho[i];
    }
    for (int i = indexAnimalRemovido + 1; i < qtdAtualDeAnimais; i++) {
        rebanhoNovaAlocacao[i - 1] = rebanho[i];
    }

    delete[] rebanho;
    rebanho = rebanhoNovaAlocacao;
    qtdAtualDeAnimais--;

    return animalExtraido;
}

Animal* Area::buscarAnimal(string id) {
    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        if (rebanho[i] != nullptr && rebanho[i]->getId() == id) {
            return rebanho[i];
        }
    }
    return nullptr;
}

double Area::getSacoGastoIndividual(string id, SacaRacao** relatorioRacoes) {
    Animal* animalAchado = buscarAnimal(id);
    if (animalAchado == nullptr) throw std::runtime_error("Esse animal nao foi encontrado");

    double sacos = animalAchado->calcularSacosDiarios(relatorioRacoes);
    return sacos * calcularFatorSuperlotacao();
}

ConsumoRacao Area::getSacosGastosNaArea(SacaRacao** relatorioRacoes) {
    ConsumoRacao total;

    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        if (rebanho[i] == nullptr) continue;

        string tipoRacao = rebanho[i]->getTipoRacao();
        double sacos = rebanho[i]->calcularSacosDiarios(relatorioRacoes);

        if (tipoRacao == "Racao Engorda") total.engorda += sacos;
        else if (tipoRacao == "Racao Avulsa") total.avulsa += sacos;
        else if (tipoRacao == "Racao Recria") total.recria += sacos;
    }

    double fator = calcularFatorSuperlotacao();
    total.engorda *= fator;
    total.avulsa *= fator;
    total.recria *= fator;

    return total;
}

double Area::getGastoIndividual(string id, double precoLeite, SacaRacao** relatorioRacoes) {
    Animal* animalAchado = buscarAnimal(id);
    if (animalAchado == nullptr) throw std::runtime_error("Esse animal nao foi encontrado");

    double gastoBase = animalAchado->calcularGastoDiario(precoLeite, relatorioRacoes);
    if (!animalAchado->getTipoRacao().empty()) {
        return gastoBase * calcularFatorSuperlotacao();
    }
    return gastoBase;
}

double Area::getGastoDaArea(double precoLeite, SacaRacao** relatorioRacoes) {
    double total = 0.0;
    double fatorLotacao = calcularFatorSuperlotacao();

    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        if (rebanho[i] != nullptr) {
            double gastoAnimal = rebanho[i]->calcularGastoDiario(precoLeite, relatorioRacoes);
            if (!rebanho[i]->getTipoRacao().empty()) {
                gastoAnimal *= fatorLotacao;
            }
            total += gastoAnimal;
        }
    }
    return total;
}

double Area::getCustoExtraDiario() { return 0.0; }

// receita, valorizacao e gasto do dia em uma passada
void Area::acumularResumoDiario(ResumoDiario& resumo, double precoLeite, double arrobaBoi, double arrobaVaca,
                                SacaRacao** relatorioRacoes) {
    const double fatorLotacao = calcularFatorSuperlotacao();
    double gastoArea = 0.0;
    ConsumoRacao sacosArea;

    for (int i = 0; i < qtdAtualDeAnimais; i++) {
        Animal* animal = rebanho[i];
        if (animal == nullptr) continue;
        const string tipoRacao = animal->getTipoRacao();

        double gastoAnimal = animal->calcularGastoDiario(precoLeite, relatorioRacoes);
        if (!tipoRacao.empty()) {
            gastoAnimal *= fatorLotacao;
        }
        gastoArea += gastoAnimal;

        const double sacos = animal->calcularSacosDiarios(relatorioRacoes);
        if (tipoRacao == "Racao Engorda") sacosArea.engorda += sacos;
        else if (tipoRacao == "Racao Avulsa") sacosArea.avulsa += sacos;
        else if (tipoRacao == "Racao Recria") sacosArea.recria += sacos;

        if (dynamic_cast<Vaca*>(animal) != nullptr) {
            resumo.receitaCaixa += animal->calcularReceitaDiaria(precoLeite);
        } else if (dynamic_cast<Boicorte*>(animal) != nullptr) {
            resumo.valorizacao += animal->calcularReceitaDiaria(arrobaBoi);
        } else if (dynamic_cast<Bezerro*>(animal) != nullptr) {
            resumo.valorizacao += animal->calcularReceitaDiaria((animal->getSexo() == 'F') ? arrobaVaca : arrobaBoi);
        }
    }

    resumo.gasto += gastoArea + getCustoExtraDiario();
    resumo.sacos.engorda += sacosArea.engorda * fatorLotacao;
    resumo.sacos.avulsa += sacosArea.avulsa * fatorLotacao;
    resumo.sacos.recria += sacosArea.recria * fatorLotacao;
}

string Area::getNomeArea()        { return nome; }
string Area::getEstadoPasto()     { return estadoPasto; }
double Area::getArea()            { return area; }
int Area::getCapacidadeMaxima()   { return capacidadeMaxima; }
int Area::getQtdAnimais()         { return qtdAtualDeAnimais; }
Animal** Area::getRebanho()       { return rebanho; }

void Area::setNomeArea(string n) {
    nome = n;
}

// ao mudar o estado, zera o desgaste e recalcula a capacidade
void Area::setEstadoPasto(string estado) {
    string novoEstado = normalizarEValidarEstadoPasto(estado);
    if (novoEstado != estadoPasto) {
        pontosDesgastePasto = 0.0;
    }
    estadoPasto = novoEstado;
    atualizarCapacidadeMaxima();
    if (qtdAtualDeAnimais > capacidadeMaxima) {
        std::cout << "Atencao: com o novo estado do pasto, a lotacao subiu para " << calcularLotacaoArea() << "%" << std::endl;
    }
}

double Area::getPontosDesgastePasto() const { return pontosDesgastePasto; }

void Area::setPontosDesgastePasto(double pontos) {
    pontosDesgastePasto = (pontos > 0.0) ? pontos : 0.0;
}

void Area::setArea(double a) {
    if (a <= 0) {
        throw std::runtime_error("A area deve ser maior que zero.");
    }
    area = a;
    atualizarCapacidadeMaxima();
    if (qtdAtualDeAnimais > capacidadeMaxima) {
        std::cout << "Atencao: com a nova area, a lotacao subiu para " << calcularLotacaoArea() << "%" << std::endl;
    }
}