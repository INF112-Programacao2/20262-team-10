#include "farm.hpp"
#include "animal.hpp"
#include "touro.hpp"
#include "boicorte.hpp"
#include "vaca.hpp"
#include "bezerro.hpp"
#include "areaQuarentena.hpp"
#include <algorithm>
#include <fstream>
#include <ostream>
#include <sstream>
#include <cstdio>
#include <iomanip>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>

static const int GERACOES_AVALIADAS = 3;
static const double SCORE_REFERENCIA = 50.0;
static const double PONTOS_POR_ANCESTRAL = 2.0;

static bool compararAncestralPorId(const SnapshotAncestral& a, const SnapshotAncestral& b) {
    return a.get_id() < b.get_id();
}

static void ordenarAncestrais(SnapshotAncestral* arr, int n) {
    if (arr == nullptr || n <= 1) return;
    std::sort(arr, arr + n, compararAncestralPorId);
}

static int buscarAncestralBinario(const SnapshotAncestral* arr, int n, const std::string& id) {
    int esq = 0, dir = n - 1;
    while (esq <= dir) {
        int meio = esq + (dir - esq) / 2;
        const std::string& atual = arr[meio].get_id();
        if (atual == id) return meio;
        if (atual < id) esq = meio + 1;
        else dir = meio - 1;
    }
    return -1;
}

static bool compararAnimalPorId(const Animal* a, const Animal* b) {
    return a->getId() < b->getId();
}

static void ordenarAnimais(Animal** arr, int n) {
    if (arr == nullptr || n <= 1) return;
    std::sort(arr, arr + n, compararAnimalPorId);
}

static int buscarIndiceAnimalBinario(Animal** arr, int n, const std::string& id) {
    int esq = 0, dir = n - 1;
    while (esq <= dir) {
        int meio = esq + (dir - esq) / 2;
        const std::string& atual = arr[meio]->getId();
        if (atual == id) return meio;
        if (atual < id) esq = meio + 1;
        else dir = meio - 1;
    }
    return -1;
}

static int contarAncestraisRec(const SnapshotAncestral* arr, int n, const std::string& id, int niveis) {
    if (id.empty() || niveis <= 0) return 0;
    int idx = buscarAncestralBinario(arr, n, id);
    if (idx == -1 || !arr[idx].get_Registrado()) return 0;
    return 1 + contarAncestraisRec(arr, n, arr[idx].getIdPai(), niveis - 1)
             + contarAncestraisRec(arr, n, arr[idx].getIdMae(), niveis - 1);
}

static double somarEfeitoAncestraisRec(const SnapshotAncestral* arr, int n, const std::string& id,
                                       int niveis, double pesoGeracao, double media) {
    if (id.empty() || niveis <= 0) return 0.0;
    int idx = buscarAncestralBinario(arr, n, id);
    if (idx == -1 || !arr[idx].get_Registrado()) return 0.0;

    double efeito = 0.0;
    if (arr[idx].get_ScoreBase() > 0.0) {
        efeito = ((arr[idx].get_ScoreBase() - media) / SCORE_REFERENCIA) * PONTOS_POR_ANCESTRAL * pesoGeracao;
    }
    return efeito
         + somarEfeitoAncestraisRec(arr, n, arr[idx].getIdPai(), niveis - 1, pesoGeracao * 0.5, media)
         + somarEfeitoAncestraisRec(arr, n, arr[idx].getIdMae(), niveis - 1, pesoGeracao * 0.5, media);
}

static void marcarAncestraisNecessariosRec(const SnapshotAncestral* arr, int n,
                                           const std::string& id, bool* necessario) {
    if (id.empty()) return;
    int idx = buscarAncestralBinario(arr, n, id);
    if (idx == -1 || necessario[idx]) return;
    necessario[idx] = true;
    marcarAncestraisNecessariosRec(arr, n, arr[idx].getIdPai(), necessario);
    marcarAncestraisNecessariosRec(arr, n, arr[idx].getIdMae(), necessario);
}

static std::string rotuloGeracao(int nivel, const std::string& lado) {
    if (nivel == 1) return lado;
    if (nivel == 2) return "Avo (" + lado + ")";
    if (nivel == 3) return "Bisavo (" + lado + ")";
    return "Geracao " + std::to_string(nivel) + " (" + lado + ")";
}

static void exibirAncestraisRec(const SnapshotAncestral* arr, int n, const std::string& id,
                                const std::string& lado, int nivel, int maxGeracoes) {
    const int LIMITE_SEGURANCA = 20;
    if (id.empty() || nivel > LIMITE_SEGURANCA) return;
    if (maxGeracoes > 0 && nivel > maxGeracoes) return;

    std::string indent(nivel * 2, ' ');
    std::string rotulo = rotuloGeracao(nivel, lado);
    int idx = buscarAncestralBinario(arr, n, id);

    if (idx == -1 || !arr[idx].get_Registrado()) {
        std::cout << indent << rotulo << ": " << id << " (sem registro detalhado)\n";
        return;
    }

    const SnapshotAncestral& s = arr[idx];
    std::cout << indent << rotulo << ": " << s.get_id()
              << " | Sexo: " << s.get_Sexo()
              << " | Peso: " << s.get_UltimoPeso() << " kg"
              << " | Idade: " << s.getUltimaIdadeMeses() << "m"
              << " | Score base: " << s.get_ScoreBase()
              << " | Status: " << (s.get_Status().empty() ? "desconhecido" : s.get_Status()) << "\n";

    exibirAncestraisRec(arr, n, s.getIdPai(), "Pai", nivel + 1, maxGeracoes);
    exibirAncestraisRec(arr, n, s.getIdMae(), "Mae", nivel + 1, maxGeracoes);
}

static int obterMaiorProximoIdGlobal() {
    std::ifstream arqFaz("./data/fazendas.txt");
    if (!arqFaz.is_open()) {
        return 1;
    }

    std::string donoLido, nomeLido, locLida, areaAtualLida;
    int baixasLidas, diaLido, proxIdLido;
    double caixaLido, lucroLido, prejuizoLido;
    int maior = 1;

    while (arqFaz >> donoLido >> nomeLido >> locLida >> areaAtualLida
                  >> baixasLidas >> caixaLido >> lucroLido >> prejuizoLido >> diaLido >> proxIdLido) {
        if (proxIdLido > maior) {
            maior = proxIdLido;
        }
    }

    arqFaz.close();
    return maior;
}

Farm::Farm(std::string s, std::string l, User* propr) {
    if (propr == nullptr) {
        throw std::invalid_argument("Proprietario da fazenda invalido!");
    }
    nome = s;
    localizacao = l;
    areaAtual = "";
    proprietario = propr;
    area = nullptr;
    qtdAreas = 0;

    ancestrais = nullptr;
    qtdAncestrais = 0;
    capacidadeAncestrais = 0;

    qtdTotalDeAnimais = 0;
    qtdBaixas = 0;
    baixas = nullptr;
    qtdBaixasLista = 0;
    capacidadeBaixas = 0;
    gastoAcumuladoMedicamentos = 0.0;
    saldoCaixa = 0.0;
    lucroAcumuladoVendas = 0.0;
    prejuizoAcumuladoMortes = 0.0;
    diaAtualSimulacao = 0;
    proximoIdAnimal = obterMaiorProximoIdGlobal();

    carregarAncestrais();
    carregarFinanceiro();
}

ContagemRebanho Farm::getContagemGlobalPorTipo() const {
    ContagemRebanho total;
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr) {
            ContagemRebanho parcial = area[i]->getContagemPorTipo();
            total.vacas += parcial.vacas;
            total.touros += parcial.touros;
            total.boisCorte += parcial.boisCorte;
            total.bezerros += parcial.bezerros;
        }
    }
    return total;
}

void Farm::listarAreas() const {
    if (qtdAreas == 0) {
        std::cout << "Nenhuma area cadastrada na fazenda.\n";
        return;
    }
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] == nullptr) continue;
        ContagemRebanho c = area[i]->getContagemPorTipo();
        std::cout << "  - " << area[i]->getNomeArea()
                  << " | Pasto: " << area[i]->getEstadoPasto()
                  << " | " << area[i]->getArea() << " ha"
                  << " | Lotacao: " << area[i]->getQtdAnimais()
                  << "/" << area[i]->getCapacidadeMaxima()
                  << " (" << area[i]->calcularLotacaoArea() << "%)"
                  << (area[i]->getNomeArea() == areaAtual ? " [ATUAL]" : "")
                  << "\n    Rebanho -> Vacas: " << c.vacas
                  << " | Touros: " << c.touros
                  << " | Bois de corte: " << c.boisCorte
                  << " | Bezerros: " << c.bezerros << "\n";
    }
}

void Farm::emitirRelatorioOperacional() {
    double gastoDia = calcularGastoTotalDiarioFazenda();
    double receitaDia = calcularReceitaCaixaDiaria();
    double valorizacaoDia = calcularValorizacaoDiariaRebanho();
    double lucroDia = receitaDia - gastoDia;
    ConsumoRacao sacosDia = calcularConsumoRacaoDiarioFazenda();
    ContagemRebanho rebanho = getContagemGlobalPorTipo();

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n--- Relatorio da Fazenda: " << nome << " (" << localizacao << ") ---" << std::endl;
    std::cout << "Dia atual: " << diaAtualSimulacao << std::endl;
    std::cout << "Total de animais: " << rebanho.total()
              << " (Vacas: " << rebanho.vacas
              << " | Touros: " << rebanho.touros
              << " | Bois de corte: " << rebanho.boisCorte
              << " | Bezerros: " << rebanho.bezerros << ")" << std::endl;

    std::cout << "\nFinanceiro diario:" << std::endl;
    std::cout << "  Receita (leite, entra no caixa): R$ " << receitaDia << std::endl;
    std::cout << "  Gasto:                           R$ " << gastoDia << std::endl;
    std::cout << "  Lucro de caixa:                  R$ " << lucroDia << std::endl;
    std::cout << "  Valorizacao do rebanho (ganho de peso, fora do caixa): R$ " << valorizacaoDia << std::endl;

    std::cout << "\nConsumo de racao (diario / estimativa 30 dias):" << std::endl;
    std::cout << "  Engorda: " << sacosDia.engorda << " sacos/dia (" << sacosDia.engorda * 30.0 << " sacos/mes)" << std::endl;
    std::cout << "  Avulsa:  " << sacosDia.avulsa << " sacos/dia (" << sacosDia.avulsa * 30.0 << " sacos/mes)" << std::endl;
    std::cout << "  Recria:  " << sacosDia.recria << " sacos/dia (" << sacosDia.recria * 30.0 << " sacos/mes)" << std::endl;

    emitirAlertas();
}

void Farm::emitirAlertas() {
    const int IDADE_DESMAME = 7;
    const int IDADE_PROMOCAO = 12;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n--- ALERTAS ---" << std::endl;

    int totalAlertas = 0;
    int bezerrosDesmame = 0;
    int bezerrosPromocao = 0;
    int boisAbate = 0;
    int animaisCarencia = 0;
    int animaisQuarentena = 0;

    if (saldoCaixa < 0.0) {
        std::cout << "ALERTA: caixa negativo (R$ " << saldoCaixa << ")." << std::endl;
        totalAlertas++;
    }

    const double lucroDiario = calcularLucroGeralDiario();
    if (lucroDiario < 0.0) {
        std::cout << "ALERTA: operacao diaria no prejuizo (R$ " << lucroDiario << "/dia)." << std::endl;
        totalAlertas++;
    }

    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] == nullptr) continue;

        if (area[i]->calcularLotacaoArea() > 100.0) {
            std::cout << "ALERTA: area '" << area[i]->getNomeArea() << "' superlotada ("
                      << area[i]->getQtdAnimais() << "/" << area[i]->getCapacidadeMaxima()
                      << ", " << area[i]->calcularLotacaoArea() << "%)." << std::endl;
            totalAlertas++;
        }

        Animal** rebanho = area[i]->getRebanho();
        const int qtd = area[i]->getQtdAnimais();
        for (int j = 0; j < qtd; j++) {
            Animal* animal = rebanho[j];
            if (animal == nullptr) continue;

            if (animal->emCarencia()) animaisCarencia++;
            if (animal->getQuarentena()) animaisQuarentena++;

            if (Bezerro* bezerro = dynamic_cast<Bezerro*>(animal)) {
                if (!bezerro->getDesmamado() && bezerro->getIdadeMeses() >= IDADE_DESMAME) {
                    bezerrosDesmame++;
                }
                if (bezerro->getIdadeMeses() >= IDADE_PROMOCAO) {
                    bezerrosPromocao++;
                }
            } else if (Boicorte* boi = dynamic_cast<Boicorte*>(animal)) {
                if (boi->prontoAbate()) boisAbate++;
            }
        }
    }

    if (bezerrosDesmame > 0) {
        std::cout << "ALERTA: " << bezerrosDesmame << " bezerro(s) pronto(s) para desmame (>= "
                  << IDADE_DESMAME << " meses)." << std::endl;
        totalAlertas++;
    }
    if (bezerrosPromocao > 0) {
        std::cout << "ALERTA: " << bezerrosPromocao << " bezerro(s) pronto(s) para promocao (>= "
                  << IDADE_PROMOCAO << " meses)." << std::endl;
        totalAlertas++;
    }
    if (boisAbate > 0) {
        std::cout << "ALERTA: " << boisAbate << " boi(s) de corte na meta de abate." << std::endl;
        totalAlertas++;
    }
    if (animaisCarencia > 0) {
        std::cout << "ALERTA: " << animaisCarencia << " animal(is) em carencia sanitaria." << std::endl;
        totalAlertas++;
    }
    if (animaisQuarentena > 0) {
        std::cout << "ALERTA: " << animaisQuarentena << " animal(is) em quarentena." << std::endl;
        totalAlertas++;
    }
    if (getQuantidadeTotalAnimais() == 0) {
        std::cout << "ALERTA: nenhum animal cadastrado na fazenda." << std::endl;
        totalAlertas++;
    }

    if (totalAlertas == 0) {
        std::cout << "Nenhum alerta critico identificado." << std::endl;
    }
}

void Farm::emitirRelatorioBreakEvenEVendas() {
    double receitaDia = calcularReceitaCaixaDiaria();
    double gastoDia = calcularGastoTotalDiarioFazenda();
    double lucroDia = receitaDia - gastoDia;
    double valorizacaoDia = calcularValorizacaoDiariaRebanho();

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n--- Caixa e Break-Even ---" << std::endl;

    std::cout << "\nFinanceiro diario (ritmo atual):" << std::endl;
    std::cout << "  Receita diaria (leite): R$ " << receitaDia << std::endl;
    std::cout << "  Gasto diario:   R$ " << gastoDia << std::endl;
    std::cout << "  Lucro/prejuizo diario de caixa: R$ " << lucroDia << std::endl;
    std::cout << "  Valorizacao diaria do rebanho (ganho de peso; vira dinheiro so na venda): R$ " << valorizacaoDia << std::endl;

    std::cout << "\nCaixa e acumulados:" << std::endl;
    std::cout << "  Saldo em caixa: R$ " << saldoCaixa << std::endl;
    std::cout << "  Total recebido em vendas: R$ " << lucroAcumuladoVendas << std::endl;
    std::cout << "  Prejuizo acumulado em mortes: R$ " << prejuizoAcumuladoMortes << std::endl;
    std::cout << "  Total de baixas: " << qtdBaixas << std::endl;
    std::cout << "  Gasto acumulado com medicamentos: R$ " << gastoAcumuladoMedicamentos << std::endl;

    std::cout << std::endl;
    if (saldoCaixa >= 0.0) {
        std::cout << "Situacao: Caixa positivo, ponto de equilibrio ja atingido." << std::endl;
    } else if (lucroDia > 0.0) {
        double razao = (-saldoCaixa) / lucroDia;
        int dias = (int)razao;
        if (razao > dias) {
            dias++;
        }
        std::cout << "Situacao: Faltam " << dias << " dias no ritmo atual para empatar o caixa." << std::endl;
    } else {
        std::cout << "Situacao: Operacao diaria no prejuizo, nao tem como empatar o caixa assim." << std::endl;
    }

    std::cout << "\nBaixas registradas:" << std::endl;
    exibirBaixas();
}

Farm::~Farm() {
    if (area != nullptr) {
        for (int i = 0; i < qtdAreas; i++) {
            delete area[i];
        }
        delete[] area;
    }
    delete[] ancestrais;
    for (int i = 0; i < qtdBaixasLista; i++) {
        delete baixas[i];
    }
    delete[] baixas;
}

static std::string formatarTextoFarmSalvar(std::string texto) {
    std::string formatado = texto.empty() ? "_" : texto;
    for (size_t i = 0; i < formatado.length(); i++) {
        if (formatado[i] == ' ') formatado[i] = '_';
    }
    return formatado;
}

static std::string formatarTextoFarmCarregar(std::string texto) {
    if (texto == "_") return "";
    for (size_t i = 0; i < texto.length(); i++) {
        if (texto[i] == '_') texto[i] = ' ';
    }
    return texto;
}

static bool lerConfigQuarentena(const std::string& idDono, const std::string& nomeFazenda, const std::string& nomeArea,
                                int& nivel, std::string& crmv, double& custo) {
    std::ifstream arq("./data/quarentena.txt");
    if (!arq.is_open()) return false;

    std::string linha;
    while (std::getline(arq, linha)) {
        std::istringstream iss(linha);
        std::string donoLido, fazendaLida, areaLida, crmvLido;
        int nivelLido;
        double custoLido;
        if (!(iss >> donoLido >> fazendaLida >> areaLida >> nivelLido >> crmvLido >> custoLido)) continue;

        if (formatarTextoFarmCarregar(donoLido) == idDono &&
            formatarTextoFarmCarregar(fazendaLida) == nomeFazenda &&
            formatarTextoFarmCarregar(areaLida) == nomeArea) {
            nivel = nivelLido;
            crmv = formatarTextoFarmCarregar(crmvLido);
            custo = custoLido;
            return true;
        }
    }
    return false;
}

void Farm::carregarAncestrais() {
    delete[] ancestrais;
    ancestrais = nullptr;
    qtdAncestrais = 0;
    capacidadeAncestrais = 0;

    std::ifstream arq("./data/ancestrais.txt");
    if (!arq.is_open()) {
        return;
    }

    SnapshotAncestral aux;
    while (aux.ler(arq)) {
        if (aux.get_id().empty()) continue;
        if (qtdAncestrais == capacidadeAncestrais) {
            int novaCap = (capacidadeAncestrais == 0) ? 16 : capacidadeAncestrais * 2;
            SnapshotAncestral* novo = new SnapshotAncestral[novaCap];
            for (int i = 0; i < qtdAncestrais; i++) {
                novo[i] = ancestrais[i];
            }
            delete[] ancestrais;
            ancestrais = novo;
            capacidadeAncestrais = novaCap;
        }
        ancestrais[qtdAncestrais++] = aux;
    }
    arq.close();

    if (qtdAncestrais > 1) {
        ordenarAncestrais(ancestrais, qtdAncestrais);
        int unico = 0;
        for (int i = 0; i < qtdAncestrais; i++) {
            if (unico > 0 && ancestrais[i].get_id() == ancestrais[unico - 1].get_id()) {
                ancestrais[unico - 1] = ancestrais[i];
            } else {
                ancestrais[unico++] = ancestrais[i];
            }
        }
        qtdAncestrais = unico;
    }
}

void Farm::salvarAncestrais() const {
    std::filesystem::create_directories("./data");
    std::ofstream temp("./data/ancestrais_temp.txt");
    if (!temp.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario de ancestrais.");
    }

    try {
        for (int i = 0; i < qtdAncestrais; i++) {
            if (ancestrais[i].get_Registrado() && !ancestrais[i].get_id().empty()) {
                ancestrais[i].escrever(temp);
                temp << "\n";
            }
        }
    } catch (...) {
        temp.close();
        std::remove("./data/ancestrais_temp.txt");
        throw;
    }

    temp.close();
    std::remove("./data/ancestrais.txt");
    std::rename("./data/ancestrais_temp.txt", "./data/ancestrais.txt");
}

// ---------------------------------------------------------------------------
// Financeiro: baixas (vendas e mortes), compra e medicamento
// A lista de baixas e o gasto acumulado com medicamentos ficam num arquivo auxiliar
// (./data/financeiro.txt) para nao mudar o formato de fazendas.txt nem dos arquivos de animais.
//   B <dono> <fazenda> <idAnimal> <tipoAnimal> <tipoBaixa 0=venda 1=morte> <valorRecebido> <custoInvestido> <dia>
//   M <dono> <fazenda> <gastoAcumuladoMedicamentos>
// ---------------------------------------------------------------------------

// arroba de referencia do animal (mesma regra de recalcularValoresVenda)
static double arrobaDeReferencia(const Animal* a, User* u) {
    const std::string tipo = a->getTipo();
    if (tipo == "vaca" || (tipo == "bezerro" && a->getSexo() == 'F')) {
        return u->getCotacaoArrobaVaca();
    }
    return u->getCotacaoArrobaBoi();
}

// preco usado para calcular a receita diaria do animal (leite para vaca, arroba para os de corte)
static double precoReferenciaReceita(const Animal* a, User* u) {
    const std::string tipo = a->getTipo();
    if (tipo == "vaca") return u->getPrecoLeite();
    if (tipo == "boicorte") return u->getCotacaoArrobaBoi();
    if (tipo == "bezerro") {
        return (a->getSexo() == 'F') ? u->getCotacaoArrobaVaca() : u->getCotacaoArrobaBoi();
    }
    return 0.0;
}

void Farm::adicionarBaixaNaLista(RegistroBaixa* baixa) {
    if (qtdBaixasLista == capacidadeBaixas) {
        int novaCap = (capacidadeBaixas == 0) ? 8 : capacidadeBaixas * 2;
        RegistroBaixa** novo = new RegistroBaixa*[novaCap];
        for (int i = 0; i < qtdBaixasLista; i++) {
            novo[i] = baixas[i];
        }
        delete[] baixas;
        baixas = novo;
        capacidadeBaixas = novaCap;
    }
    baixas[qtdBaixasLista++] = baixa;
}

void Farm::carregarFinanceiro() {
    for (int i = 0; i < qtdBaixasLista; i++) {
        delete baixas[i];
    }
    delete[] baixas;
    baixas = nullptr;
    qtdBaixasLista = 0;
    capacidadeBaixas = 0;
    gastoAcumuladoMedicamentos = 0.0;

    if (proprietario == nullptr) return;
    std::ifstream arq("./data/financeiro.txt");
    if (!arq.is_open()) return;

    const std::string idDono = proprietario->getId();
    std::string tipoRegistro;
    while (arq >> tipoRegistro) {
        std::string donoLido, fazendaLida;
        if (!(arq >> donoLido >> fazendaLida)) break;
        bool ehDestaFazenda = formatarTextoFarmCarregar(donoLido) == idDono &&
                              formatarTextoFarmCarregar(fazendaLida) == nome;

        if (tipoRegistro == "B") {
            std::string idLido, tipoLido;
            int tipoBaixa, diaLido;
            double valorLido, custoLido;
            if (!(arq >> idLido >> tipoLido >> tipoBaixa >> valorLido >> custoLido >> diaLido)) break;
            if (ehDestaFazenda) {
                adicionarBaixaNaLista(new RegistroBaixa(formatarTextoFarmCarregar(idLido),
                                                        formatarTextoFarmCarregar(tipoLido),
                                                        (tipoBaixa == 1) ? MORTE : VENDA,
                                                        valorLido, custoLido, diaLido));
            }
        } else if (tipoRegistro == "M") {
            double totalLido;
            if (!(arq >> totalLido)) break;
            if (ehDestaFazenda) gastoAcumuladoMedicamentos = totalLido;
        } else {
            break;
        }
    }
}

void Farm::salvarFinanceiro() const {
    if (proprietario == nullptr) return;
    const std::string idDono = proprietario->getId();
    const std::string caminho = "./data/financeiro.txt";
    const std::string caminhoTemp = "./data/financeiro_temp.txt";

    std::filesystem::create_directories("./data");
    std::ifstream leitura(caminho);
    std::ofstream temp(caminhoTemp);
    if (!temp.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario do financeiro.");
    }

    try {
        temp << std::setprecision(10);

        // preserva as linhas das outras fazendas
        if (leitura.is_open()) {
            std::string tipoRegistro;
            while (leitura >> tipoRegistro) {
                std::string donoLido, fazendaLida;
                if (!(leitura >> donoLido >> fazendaLida)) break;
                bool ehDestaFazenda = formatarTextoFarmCarregar(donoLido) == idDono &&
                                      formatarTextoFarmCarregar(fazendaLida) == nome;

                if (tipoRegistro == "B") {
                    std::string idLido, tipoLido;
                    int tipoBaixa, diaLido;
                    double valorLido, custoLido;
                    if (!(leitura >> idLido >> tipoLido >> tipoBaixa >> valorLido >> custoLido >> diaLido)) break;
                    if (!ehDestaFazenda) {
                        temp << "B " << donoLido << " " << fazendaLida << " " << idLido << " " << tipoLido << " "
                             << tipoBaixa << " " << valorLido << " " << custoLido << " " << diaLido << "\n";
                    }
                } else if (tipoRegistro == "M") {
                    double totalLido;
                    if (!(leitura >> totalLido)) break;
                    if (!ehDestaFazenda) {
                        temp << "M " << donoLido << " " << fazendaLida << " " << totalLido << "\n";
                    }
                } else {
                    break;
                }
            }
            leitura.close();
        }

        // grava as desta fazenda
        for (int i = 0; i < qtdBaixasLista; i++) {
            temp << "B " << formatarTextoFarmSalvar(idDono) << " " << formatarTextoFarmSalvar(nome) << " "
                 << formatarTextoFarmSalvar(baixas[i]->get_IdAnimal()) << " "
                 << formatarTextoFarmSalvar(baixas[i]->get_TipoAnimal()) << " "
                 << (baixas[i]->foiMorte() ? 1 : 0) << " "
                 << baixas[i]->get_ValorRecebido() << " "
                 << baixas[i]->get_CustoInvestido() << " "
                 << baixas[i]->get_DiaBaixa() << "\n";
        }
        if (gastoAcumuladoMedicamentos > 0.0) {
            temp << "M " << formatarTextoFarmSalvar(idDono) << " " << formatarTextoFarmSalvar(nome) << " "
                 << gastoAcumuladoMedicamentos << "\n";
        }
    } catch (...) {
        if (leitura.is_open()) leitura.close();
        temp.close();
        std::remove(caminhoTemp.c_str());
        throw;
    }

    temp.close();
    std::remove(caminho.c_str());
    std::rename(caminhoTemp.c_str(), caminho.c_str());
}

double Farm::getGastoAcumuladoMedicamentos() const {
    return gastoAcumuladoMedicamentos;
}

void Farm::exibirBaixas() const {
    std::cout << std::fixed << std::setprecision(2);
    if (qtdBaixasLista == 0) {
        std::cout << "  Nenhuma baixa registrada." << std::endl;
        return;
    }
    for (int i = 0; i < qtdBaixasLista; i++) {
        std::cout << "  ";
        baixas[i]->exibir();
    }
}

// custo estimado ate a baixa = custo sanitario + gasto diario individual x dias simulados.
// O animal nao guarda o preco de compra nem a data de entrada, entao esses dois nao entram.
double Farm::estimarCustoInvestido(Animal* a, Area* areaDoAnimal) {
    double custo = a->getHistorico().get_CustoTotal();
    if (areaDoAnimal != nullptr && diaAtualSimulacao > 0) {
        double gastoDia = areaDoAnimal->getGastoIndividual(a->getId(), proprietario->getPrecoLeite(),
                                                           proprietario->getRelatorioRacao());
        custo += gastoDia * diaAtualSimulacao;
    }
    return custo;
}

void Farm::comprarAnimal(Animal* animalComprado, const std::string& nomeArea, double valorCompra) {
    if (animalComprado == nullptr) {
        throw std::invalid_argument("Nao e possivel comprar um animal nulo!");
    }
    if (valorCompra < 0.0) {
        throw std::invalid_argument("O valor da compra nao pode ser negativo!");
    }
    // valida e insere primeiro: se falhar (area inexistente, id repetido) o caixa nao e debitado
    adicionarAnimalNaArea(nomeArea, animalComprado);
    saldoCaixa -= valorCompra;
}

bool Farm::aplicarMedicamentoNoAnimal(const std::string& idAnimal, const Medicamento& med) {
    Animal* animal = buscarAnimalGlobal(idAnimal);
    if (!animal->aplicarMedicamento(med, diaAtualSimulacao)) {
        return false;
    }
    saldoCaixa -= med.get_custo();
    gastoAcumuladoMedicamentos += med.get_custo();
    return true;
}

double Farm::venderAnimal(std::string id, double precoNegociado) {
    if (proprietario == nullptr) {
        throw std::runtime_error("Proprietario nao definido na fazenda!");
    }
    if (precoNegociado < 0.0) {
        throw std::invalid_argument("O preco negociado nao pode ser negativo!");
    }

    Animal* animal = buscarAnimalGlobal(id);
    Area* areaDoAnimal = buscarAreaDoAnimal(id);
    if (areaDoAnimal == nullptr) {
        throw std::runtime_error("Area do animal nao encontrada!");
    }
    if (animal->getQuarentena()) {
        throw std::runtime_error("Animal em quarentena nao pode ser vendido!");
    }
    if (animal->emCarencia()) {
        throw std::runtime_error("Animal em carencia sanitaria nao pode ser vendido!");
    }

    // preco negociado (> 0) ou valor de mercado sugerido pela subclasse
    double valorVenda = precoNegociado;
    if (valorVenda <= 0.0) {
        valorVenda = animal->calcularValorVendaSugerido(arrobaDeReferencia(animal, proprietario),
                                                        proprietario->getPrecoLeite());
    }
    double custoInvestido = estimarCustoInvestido(animal, areaDoAnimal);
    std::string tipo = animal->getTipo();

    // o animal e deletado aqui: tudo que precisamos dele ja foi copiado acima
    marcarAncestralRemovido(id, "vendido");
    areaDoAnimal->removerAnimal(id);
    limpezaDeAncestrais();

    saldoCaixa += valorVenda;
    lucroAcumuladoVendas += valorVenda;
    adicionarBaixaNaLista(new RegistroBaixa(id, tipo, VENDA, valorVenda, custoInvestido, diaAtualSimulacao));
    qtdBaixas++;
    return valorVenda;
}

void Farm::registrarMorte(std::string id) {
    if (proprietario == nullptr) {
        throw std::runtime_error("Proprietario nao definido na fazenda!");
    }

    Animal* animal = buscarAnimalGlobal(id);
    Area* areaDoAnimal = buscarAreaDoAnimal(id);
    if (areaDoAnimal == nullptr) {
        throw std::runtime_error("Area do animal nao encontrada!");
    }

    double custoInvestido = estimarCustoInvestido(animal, areaDoAnimal);
    std::string tipo = animal->getTipo();

    marcarAncestralRemovido(id, "morto");
    areaDoAnimal->removerAnimal(id);
    limpezaDeAncestrais();

    prejuizoAcumuladoMortes += custoInvestido;
    adicionarBaixaNaLista(new RegistroBaixa(id, tipo, MORTE, 0.0, custoInvestido, diaAtualSimulacao));
    qtdBaixas++;
}

AreaQuarentena* Farm::buscarAreaQuarentena() const {
    for (int i = 0; i < qtdAreas; i++) {
        AreaQuarentena* q = dynamic_cast<AreaQuarentena*>(area[i]);
        if (q != nullptr) return q;
    }
    return nullptr;
}

bool Farm::enviarParaQuarentena(std::string motivo, std::string idAnimal, int dias) {
    Animal* animal = buscarAnimalGlobal(idAnimal);
    Area* origem = buscarAreaDoAnimal(idAnimal);

    if (dynamic_cast<AreaQuarentena*>(origem) != nullptr) {
        throw std::runtime_error("O animal ja esta em quarentena!");
    }

    AreaQuarentena* quarentena = buscarAreaQuarentena();
    if (quarentena == nullptr) {
        throw std::runtime_error("Crie uma area de quarentena antes!");
    }

    // a receita precisa ser calculada ANTES: depois de setQuarentena(true) ela ja vem zerada
    double receitaPerdida = animal->calcularReceitaDiaria(precoReferenciaReceita(animal, proprietario));

    quarentena->entradaEmQuarentena(animal, origem, motivo, dias, receitaPerdida);
    return true;
}

bool Farm::liberarDaQuarentena(std::string idAnimal) {
    AreaQuarentena* quarentena = dynamic_cast<AreaQuarentena*>(buscarAreaDoAnimal(idAnimal));
    if (quarentena == nullptr) {
        throw std::runtime_error("Esse animal nao esta em quarentena!");
    }
    if (!quarentena->prontoAlta(idAnimal)) {
        throw std::runtime_error("Ainda faltam " + std::to_string(quarentena->getDiasRestantes(idAnimal)) + " dia(s) de quarentena.");
    }

    // confere a area de origem ANTES do darAlta: se ela nao existir mais, nada muda e o animal nao se perde
    Area* destino = buscarArea(quarentena->getAreaOrigem(idAnimal));
    if (destino == nullptr) {
        throw std::runtime_error("A area de origem nao existe mais. Crie a area de novo e tente a alta outra vez.");
    }

    Animal* animal = quarentena->darAlta(idAnimal);
    destino->adicionarAnimal(animal, true);
    return true;
}

void Farm::registrarOuAtualizarAncestral(const SnapshotAncestral& snap) {
    if (!snap.get_Registrado() || snap.get_id().empty()) return;

    int idx = buscarAncestralBinario(ancestrais, qtdAncestrais, snap.get_id());
    if (idx != -1) {
        ancestrais[idx].atualizarDados(snap.get_UltimoPeso(), snap.get_Status(),
                                       snap.get_ScoreBase(), snap.getIdPai(), snap.getIdMae(),
                                       snap.getUltimaIdadeMeses());
        return;
    }

    if (qtdAncestrais == capacidadeAncestrais) {
        int novaCap = (capacidadeAncestrais == 0) ? 16 : capacidadeAncestrais * 2;
        SnapshotAncestral* novo = new SnapshotAncestral[novaCap];
        for (int i = 0; i < qtdAncestrais; i++) {
            novo[i] = ancestrais[i];
        }
        delete[] ancestrais;
        ancestrais = novo;
        capacidadeAncestrais = novaCap;
    }

    int pos = qtdAncestrais;
    while (pos > 0 && ancestrais[pos - 1].get_id() > snap.get_id()) {
        ancestrais[pos] = ancestrais[pos - 1];
        pos--;
    }
    ancestrais[pos] = snap;
    qtdAncestrais++;
}

void Farm::registrarAncestralDeAnimal(Animal* a, const std::string& status) {
    if (a == nullptr || a->getId().empty()) return;
    registrarOuAtualizarAncestral(a->criarSnapshot(status));
}

void Farm::marcarAncestralRemovido(const std::string& id, const std::string& status) {
    if (id.empty()) return;
    Animal* animal = encontrarAnimalOpcional(id);
    if (animal != nullptr) {
        bool temVinculo = !animal->getPai().empty() || !animal->getMae().empty() || animal->getQtdFilhos() > 0;

        if (!temVinculo) {
            for (int i = 0; i < qtdAreas && !temVinculo; i++) {
                if (area[i] == nullptr) continue;
                Animal** rebanho = area[i]->getRebanho();
                int qtd = area[i]->getQtdAnimais();
                for (int j = 0; j < qtd; j++) {
                    if (rebanho[j] == nullptr) continue;
                    if (rebanho[j]->getPai() == id || rebanho[j]->getMae() == id) {
                        temVinculo = true;
                        break;
                    }
                    Vaca* v = dynamic_cast<Vaca*>(rebanho[j]);
                    if (v != nullptr && v->getPrenha() && v->getIdTouroPai() == id) {
                        temVinculo = true;
                        break;
                    }
                }
            }
        }

        if (!temVinculo) {
            for (int i = 0; i < qtdAncestrais; i++) {
                if (ancestrais[i].getIdPai() == id || ancestrais[i].getIdMae() == id) {
                    temVinculo = true;
                    break;
                }
            }
        }

        if (temVinculo) {
            animal->calcularScoreBase();
            registrarAncestralDeAnimal(animal, status);
        }
        return;
    }

    int idx = buscarAncestralBinario(ancestrais, qtdAncestrais, id);
    if (idx != -1) {
        ancestrais[idx].setStatus(status);
    }
}

void Farm::limpezaDeAncestrais() {
    if (ancestrais == nullptr || qtdAncestrais == 0) return;

    int totalVivos = getQuantidadeTotalAnimais();
    if (totalVivos == 0) {
        qtdAncestrais = 0;
        return;
    }

    ordenarAncestrais(ancestrais, qtdAncestrais);

    Animal** vivos = new Animal*[totalVivos];
    bool* necessario = new bool[qtdAncestrais];

    try {
        int idxVivos = 0;
        for (int i = 0; i < qtdAreas; ++i) {
            if (area[i] == nullptr) continue;
            Animal** rebanho = area[i]->getRebanho();
            int qtd = area[i]->getQtdAnimais();
            for (int j = 0; j < qtd; ++j) {
                if (rebanho[j] != nullptr) {
                    vivos[idxVivos++] = rebanho[j];
                }
            }
        }
        ordenarAnimais(vivos, idxVivos);

        for (int i = 0; i < qtdAncestrais; ++i) {
            necessario[i] = false;
        }

        // 1. Marca ascendentes de animais vivos, touros de vacas prenhas e filhos registrados em idFilhos
        for (int i = 0; i < idxVivos; ++i) {
            Animal* a = vivos[i];
            bool temPaiOuMae = !a->getPai().empty() || !a->getMae().empty();

            if (temPaiOuMae) {
                marcarAncestraisNecessariosRec(ancestrais, qtdAncestrais, a->getPai(), necessario);
                marcarAncestraisNecessariosRec(ancestrais, qtdAncestrais, a->getMae(), necessario);
            }

            Vaca* v = dynamic_cast<Vaca*>(a);
            if (v != nullptr && v->getPrenha() && !v->getIdTouroPai().empty()) {
                marcarAncestraisNecessariosRec(ancestrais, qtdAncestrais, v->getIdTouroPai(), necessario);
            }

            std::string* filhos = a->getFilhos();
            for (int k = 0; filhos != nullptr && k < a->getQtdFilhos(); ++k) {
                int idxFilho = buscarAncestralBinario(ancestrais, qtdAncestrais, filhos[k]);
                if (idxFilho != -1) {
                    necessario[idxFilho] = true;
                }
            }

            if (temPaiOuMae || a->getQtdFilhos() > 0) {
                int idxProprio = buscarAncestralBinario(ancestrais, qtdAncestrais, a->getId());
                if (idxProprio != -1) {
                    necessario[idxProprio] = true;
                }
            }
        }

        // 2. Marca filhos (vivos, vendidos, mortos ou removidos) que ainda possuem pai ou mae vivos na fazenda
        for (int i = 0; i < qtdAncestrais; ++i) {
            const std::string& idPai = ancestrais[i].getIdPai();
            const std::string& idMae = ancestrais[i].getIdMae();
            bool paiVivo = !idPai.empty() && buscarIndiceAnimalBinario(vivos, idxVivos, idPai) != -1;
            bool maeViva = !idMae.empty() && buscarIndiceAnimalBinario(vivos, idxVivos, idMae) != -1;

            if (paiVivo || maeViva) {
                necessario[i] = true;
                if (paiVivo) {
                    int idxPai = buscarAncestralBinario(ancestrais, qtdAncestrais, idPai);
                    if (idxPai != -1) necessario[idxPai] = true;
                }
                if (maeViva) {
                    int idxMae = buscarAncestralBinario(ancestrais, qtdAncestrais, idMae);
                    if (idxMae != -1) necessario[idxMae] = true;
                }
            }
        }

        // 3. Compacta o array descartando quem nao possui mais parentes vivos na fazenda
        int novoQtd = 0;
        for (int i = 0; i < qtdAncestrais; ++i) {
            if (necessario[i]) {
                if (novoQtd != i) {
                    ancestrais[novoQtd] = ancestrais[i];
                }
                novoQtd++;
            }
        }
        qtdAncestrais = novoQtd;
    } catch (...) {
        delete[] necessario;
        delete[] vivos;
        throw;
    }

    delete[] necessario;
    delete[] vivos;
}

const SnapshotAncestral* Farm::buscarAncestral(const std::string& id) const {
    if (id.empty()) return nullptr;
    int idx = buscarAncestralBinario(ancestrais, qtdAncestrais, id);
    return (idx != -1) ? &ancestrais[idx] : nullptr;
}

void Farm::exibirAncestrais(const std::string& idAnimal, int maxGeracoes) const {
    Animal* vivo = encontrarAnimalOpcional(idAnimal);
    const SnapshotAncestral* hist = buscarAncestral(idAnimal);

    if (vivo == nullptr && hist == nullptr) {
        std::cout << "Animal '" << idAnimal << "' nao encontrado na fazenda nem no historico genealogico.\n";
        return;
    }

    std::string idPai = (vivo != nullptr) ? vivo->getPai() : hist->getIdPai();
    std::string idMae = (vivo != nullptr) ? vivo->getMae() : hist->getIdMae();

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n--- Ancestrais de " << idAnimal << " ---\n";
    if (idPai.empty() && idMae.empty()) {
        std::cout << "  Nenhum ancestral registrado.\n";
        return;
    }

    exibirAncestraisRec(ancestrais, qtdAncestrais, idPai, "Pai", 1, maxGeracoes);
    exibirAncestraisRec(ancestrais, qtdAncestrais, idMae, "Mae", 1, maxGeracoes);
}

void Farm::exibirFilhos(const std::string& idAnimal) const {
    Animal* vivo = encontrarAnimalOpcional(idAnimal);
    const SnapshotAncestral* hist = buscarAncestral(idAnimal);

    if (vivo == nullptr && hist == nullptr) {
        std::cout << "Animal '" << idAnimal << "' nao encontrado na fazenda nem no historico genealogico.\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n--- Filhos de " << idAnimal << " ---\n";

    int encontrados = 0;
    for (int i = 0; i < qtdAncestrais; ++i) {
        if (!ancestrais[i].get_Registrado()) continue;
        if (ancestrais[i].getIdPai() == idAnimal || ancestrais[i].getIdMae() == idAnimal) {
            const SnapshotAncestral& f = ancestrais[i];
            Animal* filhoVivo = encontrarAnimalOpcional(f.get_id());
            double pesoExibir = (filhoVivo != nullptr) ? filhoVivo->getPeso() : f.get_UltimoPeso();
            int idadeExibir = (filhoVivo != nullptr) ? filhoVivo->getIdadeMeses() : f.getUltimaIdadeMeses();
            double scoreExibir = (filhoVivo != nullptr) ? filhoVivo->getScoreBase() : f.get_ScoreBase();
            std::string statusExibir = (filhoVivo != nullptr) ? "ativo" : (f.get_Status().empty() ? "removido" : f.get_Status());

            std::cout << "  - " << f.get_id()
                      << " | Sexo: " << f.get_Sexo()
                      << " | Peso: " << pesoExibir << " kg"
                      << " | Idade: " << idadeExibir << "m"
                      << " | Score base: " << scoreExibir
                      << " | Status: " << statusExibir << "\n";
            encontrados++;
        }
    }

    if (encontrados == 0) {
        std::cout << "  Nenhum filho registrado.\n";
    }
}

Animal* Farm::encontrarAnimalOpcional(const std::string& identificador) const {
    if (area == nullptr) return nullptr;
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr) {
            Animal* encontrado = area[i]->buscarAnimal(identificador);
            if (encontrado != nullptr) {
                return encontrado;
            }
        }
    }
    return nullptr;
}

void Farm::adicionarArea(Area* a, bool silencioso) {
    if (a == nullptr) {
        throw std::invalid_argument("Nao e possivel adicionar uma area nula!");
    }

    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr && area[i]->getNomeArea() == a->getNomeArea()) {
            throw std::runtime_error("Ja existe uma area com este nome na fazenda!");
        }
    }

    Area** areaNovaAlocacao = new Area*[qtdAreas + 1];

    for (int i = 0; i < qtdAreas; i++) {
        areaNovaAlocacao[i] = area[i];
    }
    areaNovaAlocacao[qtdAreas] = a;
    qtdAreas++;

    delete[] area;
    area = areaNovaAlocacao;

    if (areaAtual.empty()) {
        areaAtual = a->getNomeArea();
    }

    if (!silencioso) {
        std::cout << "Nova area --" << a->getNomeArea() << "-- foi adicionada com sucesso!" << std::endl;
    }
}

double Farm::calcularMediaScoreBase() const {
    double soma = 0.0;
    int n = 0;
    for (int i = 0; i < qtdAreas; ++i) {
        if (area[i] == nullptr) continue;
        Animal** rebanho = area[i]->getRebanho();
        for (int j = 0; j < area[i]->getQtdAnimais(); ++j) {
            if (rebanho[j] != nullptr && rebanho[j]->getScoreBase() > 0.0) {
                soma += rebanho[j]->getScoreBase();
                n++;
            }
        }
    }
    return (n > 0) ? soma / n : 50.0;
}

int Farm::coletarAnimaisVivosOrdenados(Animal** destino) {
    int idx = 0;
    for (int i = 0; i < qtdAreas; ++i) {
        if (area[i] == nullptr) continue;
        Animal** rebanho = area[i]->getRebanho();
        int qtd = area[i]->getQtdAnimais();
        for (int j = 0; j < qtd; ++j) {
            Animal* atual = rebanho[j];
            if (atual == nullptr) continue;
            atual->calcularScoreBase();
            destino[idx++] = atual;
        }
    }
    ordenarAnimais(destino, idx);
    return idx;
}

void Farm::atualizarAncestraisComVinculo(Animal** vivos, int qtdVivos) {
    bool* temVinculo = new bool[qtdVivos];
    for (int i = 0; i < qtdVivos; ++i) temVinculo[i] = false;

    try {
        // 1. Marca animais vivos que possuem pai, mae, filhos ou cobertura ativa
        for (int i = 0; i < qtdVivos; ++i) {
            Animal* a = vivos[i];
            if (!a->getPai().empty() || !a->getMae().empty() || a->getQtdFilhos() > 0) {
                temVinculo[i] = true;
            }
            if (!a->getPai().empty()) {
                int idxPai = buscarIndiceAnimalBinario(vivos, qtdVivos, a->getPai());
                if (idxPai != -1) temVinculo[idxPai] = true;
            }
            if (!a->getMae().empty()) {
                int idxMae = buscarIndiceAnimalBinario(vivos, qtdVivos, a->getMae());
                if (idxMae != -1) temVinculo[idxMae] = true;
            }
            Vaca* v = dynamic_cast<Vaca*>(a);
            if (v != nullptr && v->getPrenha() && !v->getIdTouroPai().empty()) {
                int idxTouro = buscarIndiceAnimalBinario(vivos, qtdVivos, v->getIdTouroPai());
                if (idxTouro != -1) temVinculo[idxTouro] = true;
            }
        }

        // Pais vivos de filhos ja vendidos/mortos/removidos tambem possuem vinculo
        for (int i = 0; i < qtdAncestrais; ++i) {
            if (!ancestrais[i].getIdPai().empty()) {
                int idxPai = buscarIndiceAnimalBinario(vivos, qtdVivos, ancestrais[i].getIdPai());
                if (idxPai != -1) temVinculo[idxPai] = true;
            }
            if (!ancestrais[i].getIdMae().empty()) {
                int idxMae = buscarIndiceAnimalBinario(vivos, qtdVivos, ancestrais[i].getIdMae());
                if (idxMae != -1) temVinculo[idxMae] = true;
            }
        }

        // 2. Insere ou atualiza na tabela de ancestrais apenas quem tem vinculo
        int qtdAntes = qtdAncestrais;
        for (int i = 0; i < qtdVivos; ++i) {
            if (!temVinculo[i]) continue;
            Animal* atual = vivos[i];

            int idxAnc = buscarAncestralBinario(ancestrais, qtdAntes, atual->getId());
            if (idxAnc != -1) {
                ancestrais[idxAnc].atualizarDados(atual->getPeso(), "ativo", atual->getScoreBase(),
                                                  atual->getPai(), atual->getMae(), atual->getIdadeMeses());
            } else {
                if (qtdAncestrais == capacidadeAncestrais) {
                    int novaCap = (capacidadeAncestrais == 0) ? 16 : capacidadeAncestrais * 2;
                    SnapshotAncestral* novo = new SnapshotAncestral[novaCap];
                    for (int c = 0; c < qtdAncestrais; c++) {
                        novo[c] = ancestrais[c];
                    }
                    delete[] ancestrais;
                    ancestrais = novo;
                    capacidadeAncestrais = novaCap;
                }
                ancestrais[qtdAncestrais++] = atual->criarSnapshot("ativo");
            }
        }

        if (qtdAncestrais > qtdAntes) {
            ordenarAncestrais(ancestrais, qtdAncestrais);
        }

        // 3. Remove da tabela registros sem nenhum parente vivo na fazenda
        limpezaDeAncestrais();
    } catch (...) {
        delete[] temVinculo;
        throw;
    }

    delete[] temVinculo;
}

void Farm::calcularAjusteDeDescendentes(Animal** vivos, int qtdVivos, double mediaRebanho, double* ajusteDesc) const {
    const double PONTOS_POR_DESCENDENTE = 1.5;
    const int IDADE_MINIMA_DESCENDENTE = 6;

    for (int i = 0; i < qtdVivos; ++i) ajusteDesc[i] = 0.0;

    for (int k = 0; k < qtdAncestrais; ++k) {
        const SnapshotAncestral& filho = ancestrais[k];
        if (!filho.get_Registrado()) continue;
        if (filho.getUltimaIdadeMeses() < IDADE_MINIMA_DESCENDENTE || filho.get_ScoreBase() <= 0.0) continue;

        double contrib = ((filho.get_ScoreBase() - mediaRebanho) / SCORE_REFERENCIA) * PONTOS_POR_DESCENDENTE;

        const std::string& idPai = filho.getIdPai();
        const std::string& idMae = filho.getIdMae();

        if (!idPai.empty()) {
            int idxPai = buscarIndiceAnimalBinario(vivos, qtdVivos, idPai);
            if (idxPai != -1) ajusteDesc[idxPai] += contrib;
        }
        if (!idMae.empty() && idMae != idPai) {
            int idxMae = buscarIndiceAnimalBinario(vivos, qtdVivos, idMae);
            if (idxMae != -1) ajusteDesc[idxMae] += contrib;
        }
    }
}

void Farm::aplicarScoresFinais(Animal** vivos, int qtdVivos, double mediaRebanho, const double* ajusteDesc) {
    const double TETO_AJUSTE_DESCENDENTES = 6.0;

    for (int i = 0; i < qtdVivos; ++i) {
        Animal* animal = vivos[i];

        int qtdAnc = contarAncestraisRec(ancestrais, qtdAncestrais, animal->getPai(), GERACOES_AVALIADAS)
                   + contarAncestraisRec(ancestrais, qtdAncestrais, animal->getMae(), GERACOES_AVALIADAS);

        double ajusteAnc = somarEfeitoAncestraisRec(ancestrais, qtdAncestrais, animal->getPai(), GERACOES_AVALIADAS, 1.0, mediaRebanho)
                         + somarEfeitoAncestraisRec(ancestrais, qtdAncestrais, animal->getMae(), GERACOES_AVALIADAS, 1.0, mediaRebanho);

        double descLim = ajusteDesc[i];
        if (descLim > TETO_AJUSTE_DESCENDENTES) descLim = TETO_AJUSTE_DESCENDENTES;
        if (descLim < -TETO_AJUSTE_DESCENDENTES) descLim = -TETO_AJUSTE_DESCENDENTES;

        animal->setAjusteDescendentes(descLim);
        animal->recalcularScoreGenetico(qtdAnc, ajusteAnc);
    }
}

void Farm::sincronizarFilhosNosPais(Animal** vivos, int qtdVivos) {
    for (int k = 0; k < qtdAncestrais; ++k) {
        const SnapshotAncestral& filho = ancestrais[k];
        if (!filho.get_Registrado() || filho.get_id().empty()) continue;

        const std::string& idPai = filho.getIdPai();
        const std::string& idMae = filho.getIdMae();

        if (!idPai.empty()) {
            int idxPai = buscarIndiceAnimalBinario(vivos, qtdVivos, idPai);
            if (idxPai != -1) {
                vivos[idxPai]->adicionarFilho(filho.get_id());
            }
        }
        if (!idMae.empty() && idMae != idPai) {
            int idxMae = buscarIndiceAnimalBinario(vivos, qtdVivos, idMae);
            if (idxMae != -1) {
                vivos[idxMae]->adicionarFilho(filho.get_id());
            }
        }
    }
}

// Recalcula o score genetico em O(N log N) considerando ancestrais e todos os filhos (vivos ou vendidos/removidos)
void Farm::recalcularScoresGeneticos() {
    int totalAnimais = getQuantidadeTotalAnimais();
    if (totalAnimais == 0) {
        limpezaDeAncestrais();
        return;
    }

    Animal** todos = new Animal*[totalAnimais];
    double* ajusteDesc = nullptr;

    try {
        int qtdVivos = coletarAnimaisVivosOrdenados(todos);
        ordenarAncestrais(ancestrais, qtdAncestrais);

        atualizarAncestraisComVinculo(todos, qtdVivos);
        sincronizarFilhosNosPais(todos, qtdVivos);

        double mediaRebanho = calcularMediaScoreBase();
        ajusteDesc = new double[qtdVivos];
        calcularAjusteDeDescendentes(todos, qtdVivos, mediaRebanho, ajusteDesc);
        aplicarScoresFinais(todos, qtdVivos, mediaRebanho, ajusteDesc);
        recalcularValoresVenda();
    } catch (...) {
        delete[] ajusteDesc;
        delete[] todos;
        throw;
    }

    delete[] ajusteDesc;
    delete[] todos;
}

void Farm::recalcularValoresVenda() {
    if (proprietario == nullptr) return;

    double precoLeite = proprietario->getPrecoLeite();
    double arrobaBoi = proprietario->getCotacaoArrobaBoi();
    double arrobaVaca = proprietario->getCotacaoArrobaVaca();

    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] == nullptr) continue;
        Animal** rebanho = area[i]->getRebanho();
        int qtd = area[i]->getQtdAnimais();

        for (int j = 0; j < qtd; j++) {
            if (rebanho[j] == nullptr) continue;
            std::string tipo = rebanho[j]->getTipo();
            if (tipo == "vaca") {
                rebanho[j]->calcularValorVendaSugerido(arrobaVaca, precoLeite);
            } else if (tipo == "bezerro") {
                double arrobaRef = (rebanho[j]->getSexo() == 'F') ? arrobaVaca : arrobaBoi;
                rebanho[j]->calcularValorVendaSugerido(arrobaRef, precoLeite);
            } else {
                rebanho[j]->calcularValorVendaSugerido(arrobaBoi, precoLeite);
            }
        }
    }
}

static bool compararPorScoreDecrescente(const Animal* a, const Animal* b) {
    if (a->getScoreGenetico() != b->getScoreGenetico()) {
        return a->getScoreGenetico() > b->getScoreGenetico();
    }
    if (a->getScoreBase() != b->getScoreBase()) {
        return a->getScoreBase() > b->getScoreBase();
    }
    return a->getId() < b->getId();
}

static bool compararPorValorVendaDecrescente(const Animal* a, const Animal* b) {
    if (a->getValorVendaSugerido() != b->getValorVendaSugerido()) {
        return a->getValorVendaSugerido() > b->getValorVendaSugerido();
    }
    if (a->getScoreGenetico() != b->getScoreGenetico()) {
        return a->getScoreGenetico() > b->getScoreGenetico();
    }
    return a->getId() < b->getId();
}

static void exibirRankingAnimais(Farm* fazenda, Area** areas, int qtdAreas, int quantidade, bool porValorVenda) {
    if (quantidade <= 0) {
        throw std::invalid_argument("A quantidade de animais do ranking deve ser maior que zero!");
    }

    int totalAnimais = fazenda->getQuantidadeTotalAnimais();
    if (totalAnimais <= 0) {
        std::cout << "\nNenhum animal cadastrado na fazenda para gerar ranking.\n";
        return;
    }

    fazenda->recalcularScoresGeneticos();

    Animal** lista = new Animal*[totalAnimais];
    int qtdColetada = 0;

    try {
        for (int i = 0; i < qtdAreas; i++) {
            if (areas[i] == nullptr) continue;
            Animal** rebanho = areas[i]->getRebanho();
            int qtd = areas[i]->getQtdAnimais();
            for (int j = 0; j < qtd; j++) {
                if (rebanho[j] != nullptr) {
                    lista[qtdColetada++] = rebanho[j];
                }
            }
        }

        if (porValorVenda) {
            std::sort(lista, lista + qtdColetada, compararPorValorVendaDecrescente);
        } else {
            std::sort(lista, lista + qtdColetada, compararPorScoreDecrescente);
        }

        int limite = (quantidade < qtdColetada) ? quantidade : qtdColetada;
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "\n=== TOP " << limite << " ANIMAIS POR "
                  << (porValorVenda ? "VALOR DE VENDA SUGERIDO" : "SCORE GENETICO")
                  << " (Total no rebanho: " << qtdColetada << ") ===\n";

        for (int i = 0; i < limite; i++) {
            Animal* a = lista[i];
            Area* areaAtualAnimal = fazenda->buscarAreaDoAnimal(a->getId());
            std::string nomeArea = (areaAtualAnimal != nullptr) ? areaAtualAnimal->getNomeArea() : "Sem area";

            std::cout << "#" << (i + 1)
                      << " | ID: " << a->getId()
                      << " | Tipo: " << a->getTipo()
                      << " | Area: " << nomeArea
                      << " | Peso: " << a->getPeso() << " kg"
                      << " | Idade: " << a->getIdadeMeses() << "m"
                      << " | Filhos: " << a->getQtdFilhos();

            if (porValorVenda) {
                std::cout << " | Valor venda: R$ " << a->getValorVendaSugerido()
                          << " | Score: " << a->getScoreGenetico() << "\n";
            } else {
                std::cout << " | Score: " << a->getScoreGenetico()
                          << " (base: " << a->getScoreBase() << ")"
                          << " | Valor venda: R$ " << a->getValorVendaSugerido() << "\n";
            }
        }
    } catch (...) {
        delete[] lista;
        throw;
    }

    delete[] lista;
}

void Farm::listarTopAnimaisPorScore(int quantidade) {
    exibirRankingAnimais(this, area, qtdAreas, quantidade, false);
}

void Farm::listarTopAnimaisPorValorVenda(int quantidade) {
    exibirRankingAnimais(this, area, qtdAreas, quantidade, true);
}

static void salvarAnimaisPorTipoEmLote(const std::string& tipo, const std::string& caminho,
                                       const std::string& caminhoTemp, Animal** vivosOrdenados, int qtdVivos) {
    bool temAnimalDoTipo = false;
    for (int i = 0; i < qtdVivos; i++) {
        if (vivosOrdenados[i]->getTipo() == tipo) {
            temAnimalDoTipo = true;
            break;
        }
    }
    if (!temAnimalDoTipo) return;

    std::ifstream leitura(caminho);
    std::ofstream temp(caminhoTemp);
    if (!temp.is_open()) {
        if (leitura.is_open()) leitura.close();
        throw std::runtime_error("Falha ao criar arquivo temporario: " + caminhoTemp);
    }

    try {
        if (leitura.is_open()) {
            std::string linha;
            while (std::getline(leitura, linha)) {
                std::istringstream iss(linha);
                std::string idLido;
                if (!(iss >> idLido)) continue;

                int idx = buscarIndiceAnimalBinario(vivosOrdenados, qtdVivos, idLido);
                if (idx == -1) {
                    idx = buscarIndiceAnimalBinario(vivosOrdenados, qtdVivos, formatarTextoFarmCarregar(idLido));
                }
                if (idx == -1 || vivosOrdenados[idx]->getTipo() != tipo) {
                    temp << linha << "\n";
                }
            }
            leitura.close();
        }

        for (int i = 0; i < qtdVivos; i++) {
            if (vivosOrdenados[i]->getTipo() == tipo) {
                vivosOrdenados[i]->escreverLinhaArquivo(temp);
            }
        }
    } catch (...) {
        if (leitura.is_open()) leitura.close();
        temp.close();
        std::remove(caminhoTemp.c_str());
        throw;
    }

    temp.close();
    std::remove(caminho.c_str());
    std::rename(caminhoTemp.c_str(), caminho.c_str());
}

void Farm::salvarFazenda() {
    if (proprietario == nullptr) throw std::runtime_error("Proprietario invalido para salvar fazenda!");
    if (nome.empty()) throw std::invalid_argument("Nome da fazenda invalido!");

    recalcularScoresGeneticos();

    std::filesystem::create_directories("./data");
    std::string idDono = proprietario->getId();

    //Salva tabela compartilhada de ancestrais (ja filtrada e limpa)
    salvarAncestrais();

    //Salva baixas e gasto acumulado com medicamentos
    salvarFinanceiro();

    //Salva dados da fazenda
    std::ifstream leituraFaz("./data/fazendas.txt");
    std::ofstream tempFaz("./data/fazendas_temp.txt");
    if (!tempFaz.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario de fazendas.");
    }
    // 10 digitos significativos: com a precisao padrao (6) um caixa acima de 1 milhao viraria "1.23457e+06"
    // e perderia dezenas de reais a cada salvamento (ficou relevante depois da simulacao de varios anos)
    tempFaz << std::setprecision(10);

    bool fazendaAtualizada = false;

    try {
        if (leituraFaz.is_open()) {
            std::string donoLido, nomeLido, locLida, areaAtualLida;
            int baixasLidas, diaLido, proxIdLido;
            double caixaLido, lucroLido, prejuizoLido;

            while (leituraFaz >> donoLido >> nomeLido >> locLida >> areaAtualLida
                              >> baixasLidas >> caixaLido >> lucroLido >> prejuizoLido >> diaLido >> proxIdLido) {
                std::string donoFmt = formatarTextoFarmCarregar(donoLido);
                std::string nomeFmt = formatarTextoFarmCarregar(nomeLido);

                if (donoFmt == idDono && nomeFmt == nome) {
                    tempFaz << formatarTextoFarmSalvar(idDono) << " "
                            << formatarTextoFarmSalvar(nome) << " "
                            << formatarTextoFarmSalvar(localizacao) << " "
                            << formatarTextoFarmSalvar(areaAtual) << " "
                            << qtdBaixas << " "
                            << saldoCaixa << " "
                            << lucroAcumuladoVendas << " "
                            << prejuizoAcumuladoMortes << " "
                            << diaAtualSimulacao << " "
                            << proximoIdAnimal << "\n";
                    fazendaAtualizada = true;
                } else {
                    tempFaz << donoLido << " " << nomeLido << " " << locLida << " " << areaAtualLida << " "
                            << baixasLidas << " " << caixaLido << " " << lucroLido << " "
                            << prejuizoLido << " " << diaLido << " " << proxIdLido << "\n";
                }
            }
            leituraFaz.close();
        }

        if (!fazendaAtualizada) {
            tempFaz << formatarTextoFarmSalvar(idDono) << " "
                    << formatarTextoFarmSalvar(nome) << " "
                    << formatarTextoFarmSalvar(localizacao) << " "
                    << formatarTextoFarmSalvar(areaAtual) << " "
                    << qtdBaixas << " "
                    << saldoCaixa << " "
                    << lucroAcumuladoVendas << " "
                    << prejuizoAcumuladoMortes << " "
                    << diaAtualSimulacao << " "
                    << proximoIdAnimal << "\n";
        }
    } catch (...) {
        if (leituraFaz.is_open()) leituraFaz.close();
        tempFaz.close();
        std::remove("./data/fazendas_temp.txt");
        throw;
    }

    tempFaz.close();
    std::remove("./data/fazendas.txt");
    std::rename("./data/fazendas_temp.txt", "./data/fazendas.txt");

    //Salva areas da fazenda
    std::ifstream leituraAreas("./data/areas.txt");
    std::ofstream tempAreas("./data/areas_temp.txt");
    if (!tempAreas.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario de areas.");
    }

    try {
        if (leituraAreas.is_open()) {
            std::string donoLido, fazendaLida, nomeAreaLida, estadoLido;
            double hectaresLidos;
            int qtdAnimaisLida;

            while (leituraAreas >> donoLido >> fazendaLida >> nomeAreaLida >> estadoLido >> hectaresLidos >> qtdAnimaisLida) {
                std::string donoFmt = formatarTextoFarmCarregar(donoLido);
                std::string fazendaFmt = formatarTextoFarmCarregar(fazendaLida);

                if (donoFmt == idDono && fazendaFmt == nome) {
                    for (int i = 0; i < qtdAnimaisLida; i++) {
                        std::string tipoSkip, idSkip;
                        leituraAreas >> tipoSkip >> idSkip;
                    }
                } else {
                    tempAreas << donoLido << " " << fazendaLida << " " << nomeAreaLida << " "
                              << estadoLido << " " << hectaresLidos << " " << qtdAnimaisLida;
                    for (int i = 0; i < qtdAnimaisLida; i++) {
                        std::string tipoCopia, idCopia;
                        leituraAreas >> tipoCopia >> idCopia;
                        tempAreas << " " << tipoCopia << " " << idCopia;
                    }
                    tempAreas << "\n";
                }
            }
            leituraAreas.close();
        }

        for (int i = 0; i < qtdAreas; i++) {
            if (area[i] != nullptr) {
                area[i]->escreverNoArquivo(tempAreas, idDono, nome);
            }
        }
    } catch (...) {
        if (leituraAreas.is_open()) leituraAreas.close();
        tempAreas.close();
        std::remove("./data/areas_temp.txt");
        throw;
    }

    tempAreas.close();
    std::remove("./data/areas.txt");
    std::rename("./data/areas_temp.txt", "./data/areas.txt");

    salvarDesgastePasto();
    salvarQuarentena();
    salvarHistoricos();

    //Salva todos os animais em 1 unica passada por especie
    int totalAnimais = getQuantidadeTotalAnimais();
    if (totalAnimais > 0) {
        Animal** vivos = new Animal*[totalAnimais];
        try {
            int qtdVivos = 0;
            for (int i = 0; i < qtdAreas; i++) {
                if (area[i] == nullptr) continue;
                Animal** rebanho = area[i]->getRebanho();
                int qtd = area[i]->getQtdAnimais();
                for (int j = 0; j < qtd; j++) {
                    if (rebanho[j] != nullptr) {
                        vivos[qtdVivos++] = rebanho[j];
                    }
                }
            }
            ordenarAnimais(vivos, qtdVivos);

            salvarAnimaisPorTipoEmLote("vaca", "./data/vacas.txt", "./data/vacas_temp.txt", vivos, qtdVivos);
            salvarAnimaisPorTipoEmLote("touro", "./data/touros.txt", "./data/touros_temp.txt", vivos, qtdVivos);
            salvarAnimaisPorTipoEmLote("boicorte", "./data/boicortes.txt", "./data/boicortes_temp.txt", vivos, qtdVivos);
            salvarAnimaisPorTipoEmLote("bezerro", "./data/bezerros.txt", "./data/bezerros_temp.txt", vivos, qtdVivos);
        } catch (...) {
            delete[] vivos;
            throw;
        }
        delete[] vivos;
    }
}

struct IndiceAnimalCarregar {
    std::string id;
    std::string tipo;
    Area* area;
    bool carregado;
};

static bool compararIndiceCarregarPorId(const IndiceAnimalCarregar& a, const IndiceAnimalCarregar& b) {
    return a.id < b.id;
}

static int buscarIndiceCarregarBinario(const IndiceAnimalCarregar* arr, int n, const std::string& id) {
    int esq = 0, dir = n - 1;
    while (esq <= dir) {
        int meio = esq + (dir - esq) / 2;
        if (arr[meio].id == id) return meio;
        if (arr[meio].id < id) esq = meio + 1;
        else dir = meio - 1;
    }
    return -1;
}

static void carregarAnimaisDeArquivoPorTipo(const std::string& tipo, const std::string& caminho,
                                           IndiceAnimalCarregar* indice, int qtdIndice) {
    bool precisa = false;
    for (int i = 0; i < qtdIndice; i++) {
        if (indice[i].tipo == tipo) {
            precisa = true;
            break;
        }
    }
    if (!precisa) return;

    std::ifstream arq(caminho);
    if (!arq.is_open()) return;

    try {
        while (true) {
            Animal* a = nullptr;
            if (tipo == "vaca") a = Vaca::carregarProximo(arq);
            else if (tipo == "touro") a = Touro::carregarProximo(arq);
            else if (tipo == "boicorte") a = Boicorte::carregarProximo(arq);
            else if (tipo == "bezerro") a = Bezerro::carregarProximo(arq);

            if (a == nullptr) break;

            int idx = buscarIndiceCarregarBinario(indice, qtdIndice, a->getId());
            if (idx != -1 && indice[idx].tipo == tipo && !indice[idx].carregado) {
                indice[idx].carregado = true;
                indice[idx].area->adicionarAnimal(a, true);
            } else {
                delete a;
            }
        }
    } catch (...) {
        arq.close();
        throw;
    }
    arq.close();
}

Farm* Farm::carregarFazenda(User* proprietario, std::string nomeFazenda) {
    if (proprietario == nullptr) throw std::invalid_argument("Proprietario invalido!");

    std::ifstream arqFaz("./data/fazendas.txt");
    if (!arqFaz.is_open()) {
        return nullptr;
    }

    std::string idDono = proprietario->getId();
    Farm* fazendaCarregada = nullptr;
    std::string areaSelecionadaSalva = "";
    IndiceAnimalCarregar* indice = nullptr;
    int qtdIndice = 0;
    int capIndice = 0;

    try {
        std::string donoLido, nomeLido, locLida, areaAtualLida;
        int baixasLidas, diaLido, proxIdLido;
        double caixaLido, lucroLido, prejuizoLido;

        while (arqFaz >> donoLido >> nomeLido >> locLida >> areaAtualLida
                      >> baixasLidas >> caixaLido >> lucroLido >> prejuizoLido >> diaLido >> proxIdLido) {
            std::string donoFmt = formatarTextoFarmCarregar(donoLido);
            std::string nomeFmt = formatarTextoFarmCarregar(nomeLido);

            if (donoFmt == idDono && (nomeFazenda.empty() || nomeFmt == nomeFazenda)) {
                fazendaCarregada = new Farm(nomeFmt, formatarTextoFarmCarregar(locLida), proprietario);
                fazendaCarregada->qtdBaixas = baixasLidas;
                fazendaCarregada->saldoCaixa = caixaLido;
                fazendaCarregada->lucroAcumuladoVendas = lucroLido;
                fazendaCarregada->prejuizoAcumuladoMortes = prejuizoLido;
                fazendaCarregada->diaAtualSimulacao = diaLido;
                int maiorGlobal = obterMaiorProximoIdGlobal();
                int proxBase = (proxIdLido > 0) ? proxIdLido : 1;
                fazendaCarregada->proximoIdAnimal = (proxBase > maiorGlobal) ? proxBase : maiorGlobal;
                areaSelecionadaSalva = formatarTextoFarmCarregar(areaAtualLida);
                break;
            }
        }
        arqFaz.close();

        if (fazendaCarregada == nullptr) {
            return nullptr;
        }

        std::ifstream arqAreas("./data/areas.txt");
        if (arqAreas.is_open()) {
            std::string donoArea, fazendaArea, nomeAreaLida, estadoLido;
            double hectaresLidos;
            int qtdAnimaisLida;

            while (arqAreas >> donoArea >> fazendaArea >> nomeAreaLida >> estadoLido >> hectaresLidos >> qtdAnimaisLida) {
                std::string donoFmt = formatarTextoFarmCarregar(donoArea);
                std::string fazendaFmt = formatarTextoFarmCarregar(fazendaArea);

                if (donoFmt == idDono && fazendaFmt == fazendaCarregada->nome) {
                   const std::string nomeAreaFmt = formatarTextoFarmCarregar(nomeAreaLida);
                    const std::string estadoFmt = formatarTextoFarmCarregar(estadoLido);
                    Area* novaArea = nullptr;

                    // se a area esta no arquivo da quarentena, ela volta como AreaQuarentena
                    int nivelQ = 1;
                    std::string crmvQ;
                    double custoQ = 0.0;
                    if (lerConfigQuarentena(idDono, fazendaCarregada->nome, nomeAreaFmt, nivelQ, crmvQ, custoQ)) {
                        AreaQuarentena* q = new AreaQuarentena(nomeAreaFmt, hectaresLidos, nivelQ, crmvQ);
                        try {
                            q->setCustoDiarioIsolamento(custoQ);
                            q->setEstadoPasto(estadoFmt);
                        } catch (...) {
                            delete q;
                            throw;
                        }
                        novaArea = q;
                    } else {
                        novaArea = new Area(nomeAreaFmt, estadoFmt, hectaresLidos);
                    }
                    fazendaCarregada->adicionarArea(novaArea, true);

                    for (int i = 0; i < qtdAnimaisLida; i++) {
                        std::string tipoLido, idAnimalLido;
                        if (!(arqAreas >> tipoLido >> idAnimalLido)) break;

                        if (qtdIndice == capIndice) {
                            int novaCap = (capIndice == 0) ? 64 : capIndice * 2;
                            IndiceAnimalCarregar* novo = new IndiceAnimalCarregar[novaCap];
                            for (int k = 0; k < qtdIndice; k++) novo[k] = indice[k];
                            delete[] indice;
                            indice = novo;
                            capIndice = novaCap;
                        }
                        indice[qtdIndice].id = formatarTextoFarmCarregar(idAnimalLido);
                        indice[qtdIndice].tipo = formatarTextoFarmCarregar(tipoLido);
                        indice[qtdIndice].area = novaArea;
                        indice[qtdIndice].carregado = false;
                        qtdIndice++;
                    }
                } else {
                    for (int i = 0; i < qtdAnimaisLida; i++) {
                        std::string tipoSkip, idSkip;
                        arqAreas >> tipoSkip >> idSkip;
                    }
                }
            }
            arqAreas.close();
        }

        fazendaCarregada->carregarDesgastePasto();

        if (qtdIndice > 0) {
            std::sort(indice, indice + qtdIndice, compararIndiceCarregarPorId);
            carregarAnimaisDeArquivoPorTipo("vaca", "./data/vacas.txt", indice, qtdIndice);
            carregarAnimaisDeArquivoPorTipo("touro", "./data/touros.txt", indice, qtdIndice);
            carregarAnimaisDeArquivoPorTipo("boicorte", "./data/boicortes.txt", indice, qtdIndice);
            carregarAnimaisDeArquivoPorTipo("bezerro", "./data/bezerros.txt", indice, qtdIndice);
        }

        delete[] indice;
        indice = nullptr;

        fazendaCarregada->carregarFichasQuarentena();
        fazendaCarregada->reconciliarQuarentena();
        fazendaCarregada->carregarHistoricos();

        if (!areaSelecionadaSalva.empty()) {
            fazendaCarregada->areaAtual = areaSelecionadaSalva;
        }

        return fazendaCarregada;
    } catch (...) {
        delete[] indice;
        delete fazendaCarregada;
        throw;
    }
}

void Farm::removerArea(Area* a) {
    if (a == nullptr) {
        throw std::invalid_argument("Area invalida para remocao!");
    }

    int indexAreaRemovido = -1;

    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr && area[i]->getNomeArea() == a->getNomeArea()) {
            if (area[i]->getQtdAnimais() > 0) {
                throw std::runtime_error("Voce nao pode remover essa area, existem animais nela!");
            }
            indexAreaRemovido = i;
            break;
        }
    }

    if (indexAreaRemovido == -1) {
        throw std::runtime_error("Area nao encontrada na fazenda!");
    }

    std::string nomeRemovido = area[indexAreaRemovido]->getNomeArea();
    delete area[indexAreaRemovido];

    if (qtdAreas - 1 == 0) {
        delete[] area;
        area = nullptr;
        qtdAreas = 0;
    } else {
        Area** areaNovaAlocacao = new Area*[qtdAreas - 1];

        for (int i = 0; i < indexAreaRemovido; i++) {
            areaNovaAlocacao[i] = area[i];
        }
        for (int i = indexAreaRemovido + 1; i < qtdAreas; i++) {
            areaNovaAlocacao[i - 1] = area[i];
        }

        delete[] area;
        area = areaNovaAlocacao;
        qtdAreas--;
    }

    if (areaAtual == nomeRemovido) {
        areaAtual = (qtdAreas > 0 && area[0] != nullptr) ? area[0]->getNomeArea() : "";
    }

    std::cout << "Area removida com sucesso!" << std::endl;
}

int Farm::getQuantidadeTotalAnimais() {
    qtdTotalDeAnimais = 0;
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr) {
            qtdTotalDeAnimais += area[i]->getQtdAnimais();
        }
    }
    return qtdTotalDeAnimais;
}

void Farm::selecionarArea(std::string n) {
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr && area[i]->getNomeArea() == n) {
            std::cout << "Area: " << area[i]->getNomeArea() << " selecionada." << std::endl;
            areaAtual = n;
            return;
        }
    }
    throw std::runtime_error("Area nao encontrada na fazenda!");
}

int Farm::promoverAnimalGlobal(bool confirmar) {
    if (area == nullptr || qtdAreas == 0) {
        throw std::runtime_error("Nenhuma area alocada na fazenda!");
    }

    int totalPromovidos = 0;
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr) {
            totalPromovidos += area[i]->promoverAnimal(confirmar);
        }
    }
    return totalPromovidos;
}

Animal* Farm::buscarAnimalGlobal(std::string identificador) {
    Animal* encontrado = encontrarAnimalOpcional(identificador);
    if (encontrado != nullptr) {
        return encontrado;
    }
    throw std::out_of_range("Animal nao encontrado em nenhuma area!");
}

Area* Farm::buscarAreaDoAnimal(const std::string& id) const {
    if (area == nullptr || id.empty()) return nullptr;
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr && area[i]->buscarAnimal(id) != nullptr) {
            return area[i];
        }
    }
    return nullptr;
}

Area* Farm::buscarArea(const std::string& nomeArea) const {
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr && area[i]->getNomeArea() == nomeArea) {
            return area[i];
        }
    }
    return nullptr;
}

std::string Farm::getAreaAtual() const {
    return areaAtual;
}

bool Farm::transferirAnimalEntreAreas(std::string idAnimal, std::string nomeArea) {
    int indexOrigem = -1;
    int indexDestino = -1;

    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] == nullptr) continue;
        if (area[i]->getNomeArea() == nomeArea) {
            indexDestino = i;
        }
        if (area[i]->buscarAnimal(idAnimal) != nullptr) {
            indexOrigem = i;
        }
    }

    if (indexOrigem == -1) {
        throw std::invalid_argument("Erro: Animal de id " + idAnimal + " nao encontrado em nenhuma area para transferencia.");
    }
    if (indexDestino == -1) {
        throw std::invalid_argument("Erro: Area de destino nao encontrada na fazenda.");
    }
    if (indexOrigem == indexDestino) {
        return true;
    }

    if (dynamic_cast<AreaQuarentena*>(area[indexOrigem]) != nullptr or dynamic_cast<AreaQuarentena*>(area[indexDestino]) != nullptr){
            throw std::runtime_error("Use o menu de quarentena para enviar ou liberar animais da quarentena!");
    }
    if (area[indexDestino]->buscarAnimal(idAnimal) != nullptr) {
        throw std::runtime_error("Ja existe um animal com este ID na area de destino.");
    }

    Animal* temporario = area[indexOrigem]->extrairAnimal(idAnimal);
    if (temporario == nullptr) {
        throw std::runtime_error("Erro ao extrair animal da area de origem.");
    }

    try {
        area[indexDestino]->adicionarAnimal(temporario);
    } catch (...) {
        area[indexOrigem]->adicionarAnimal(temporario, true);
        throw;
    }

    std::cout << "Animal transferido com sucesso para a area " << nomeArea << std::endl;
    return true;
}

bool Farm::transferirLoteDeAnimaisEntreAreas(std::string* ids, int qtdAnimais, std::string areaDestino) {
    if (ids == nullptr || qtdAnimais <= 0) {
        throw std::invalid_argument("Lista de animais invalida para transferencia em lote.");
    }

    bool destinoExiste = false;
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr && area[i]->getNomeArea() == areaDestino) {
            destinoExiste = true;
            break;
        }
    }
    if (!destinoExiste) {
        throw std::invalid_argument("Erro: Area de destino nao encontrada na fazenda.");
    }

    for (int i = 0; i < qtdAnimais; i++) {
        buscarAnimalGlobal(ids[i]);
    }

    for (int i = 0; i < qtdAnimais; i++) {
        transferirAnimalEntreAreas(ids[i], areaDestino);
    }
    return true;
}

void Farm::realizarCobertura(const std::string& idMacho, const std::string& idFemea) {
    Animal* macho = buscarAnimalGlobal(idMacho);
    Animal* femea = buscarAnimalGlobal(idFemea);
    Touro* touro = dynamic_cast<Touro*>(macho);
    Vaca* vaca = dynamic_cast<Vaca*>(femea);

    if (touro == nullptr) throw std::invalid_argument("O animal informado como macho nao e um touro!");
    if (vaca == nullptr) throw std::invalid_argument("O animal informado como femea nao e uma vaca!");

    touro->cobrirFemea(vaca);
    registrarAncestralDeAnimal(touro, "ativo");
}

std::string Farm::registrarNascimento(const std::string& idFemea, const std::string& nomeArea, char sexo, double peso, std::string id, bool silencioso){
    if (sexo != 'M' && sexo != 'F') throw std::invalid_argument("Sexo invalido!");
    if (peso <= 0) throw std::invalid_argument("Peso invalido!");

    if (!id.empty() && encontrarAnimalOpcional(id) != nullptr) {
        throw std::invalid_argument("ID do filhote ja existente na fazenda!");
    }

    Animal* femea = buscarAnimalGlobal(idFemea);
    Vaca* mae = dynamic_cast<Vaca*>(femea);
    if (mae == nullptr) throw std::invalid_argument("Mae do bezerro nao encontrada!");
    if (!mae->getPrenha()) throw std::runtime_error("Esta vaca nao esta prenha!");

    Area* destino = buscarArea(nomeArea);
    if (destino == nullptr) {
        throw std::invalid_argument("Area de destino nao encontrada!");
    }

    if (dynamic_cast<AreaQuarentena*>(destino) != nullptr) {
        throw std::runtime_error("Animais so entram na quarentena pelo menu de quarentena!");
    }

    if (id.empty()) {
        id = gerarProximoId("bezerro");
    }

    Bezerro* filhote = new Bezerro(id, sexo, peso);
    bool inseridoNaArea = false;
    try {
        std::string idPai = mae->getIdTouroPai();
        filhote->setIdMae(idFemea);
        filhote->setIdPai(idPai);

        mae->calcularScoreBase();
        registrarAncestralDeAnimal(mae, "ativo");

        Animal* machoVivo = idPai.empty() ? nullptr : encontrarAnimalOpcional(idPai);
        if (machoVivo != nullptr) {
            machoVivo->calcularScoreBase();
            registrarAncestralDeAnimal(machoVivo, "ativo");
        }

        double mediaRebanho = calcularMediaScoreBase();
        int qtdAnc = contarAncestraisRec(ancestrais, qtdAncestrais, idPai, GERACOES_AVALIADAS)
                   + contarAncestraisRec(ancestrais, qtdAncestrais, idFemea, GERACOES_AVALIADAS);
        double ajusteAnc = somarEfeitoAncestraisRec(ancestrais, qtdAncestrais, idPai, GERACOES_AVALIADAS, 1.0, mediaRebanho)
                         + somarEfeitoAncestraisRec(ancestrais, qtdAncestrais, idFemea, GERACOES_AVALIADAS, 1.0, mediaRebanho);

        filhote->setPesoNascimento(peso);
        filhote->calcularScoreBase();
        filhote->recalcularScoreGenetico(qtdAnc, ajusteAnc);

        destino->adicionarAnimal(filhote, silencioso);
        inseridoNaArea = true;

        mae->parir();
        mae->adicionarFilho(id);

        if (machoVivo != nullptr) {
            machoVivo->adicionarFilho(id);
        }

        registrarAncestralDeAnimal(filhote, "ativo");
    } catch (...) {
        if (!inseridoNaArea) {
            delete filhote;
        }
        throw;
    }

    return id;
}

// Resumo do dia da fazenda inteira (receita de caixa, valorizacao, gasto e sacas) em UMA passada pelo rebanho
ResumoDiario Farm::calcularResumoDiarioFazenda() {
    if (proprietario == nullptr) {
        throw std::runtime_error("Proprietario nao definido na fazenda!");
    }

    ResumoDiario resumo;
    const double precoLeite = proprietario->getPrecoLeite();
    const double arrobaBoi = proprietario->getCotacaoArrobaBoi();
    const double arrobaVaca = proprietario->getCotacaoArrobaVaca();
    SacaRacao** relatorio = proprietario->getRelatorioRacao();

    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr) {
            area[i]->acumularResumoDiario(resumo, precoLeite, arrobaBoi, arrobaVaca, relatorio);
        }
    }
    return resumo;
}

double Farm::calcularGastoTotalDiarioFazenda() {
    return calcularResumoDiarioFazenda().gasto;
}

// Receita que vira DINHEIRO no caixa: so o leite das vacas (a venda de animal entra pelo venderAnimal)
double Farm::calcularReceitaCaixaDiaria() {
    return calcularResumoDiarioFazenda().receitaCaixa;
}

// Valorizacao do rebanho: ganho de peso de boi de corte e bezerro. NAO e dinheiro no caixa: so vira dinheiro
// quando o animal for vendido (somar os dois contaria o mesmo ganho duas vezes)
double Farm::calcularValorizacaoDiariaRebanho() {
    return calcularResumoDiarioFazenda().valorizacao;
}

// lucro de CAIXA do dia (leite - gastos); a valorizacao do rebanho fica de fora
double Farm::calcularLucroGeralDiario() {
    const ResumoDiario dia = calcularResumoDiarioFazenda();
    return dia.receitaCaixa - dia.gasto;
}

std::string Farm::gerarProximoId(const std::string& tipo) {
    std::string prefixo = "AN";
    if (tipo == "vaca") prefixo = "VC";
    else if (tipo == "touro") prefixo = "TR";
    else if (tipo == "boicorte") prefixo = "BC";
    else if (tipo == "bezerro") prefixo = "BZ";

    std::string novoId;
    do {
        novoId = prefixo + std::to_string(proximoIdAnimal++);
    } while (encontrarAnimalOpcional(novoId) != nullptr);

    return novoId;
}

void Farm::adicionarAnimalNaArea(const std::string& nomeArea, Animal* a, bool silencioso) {
    if (a == nullptr) {
        throw std::invalid_argument("Nao e possivel adicionar um animal nulo!");
    }
    if (a->getId().empty() || encontrarAnimalOpcional(a->getId()) != nullptr) {
        throw std::runtime_error("ID invalido ou ja existente em alguma area da fazenda!");
    }

    Area* destino = buscarArea(nomeArea);
    if (destino == nullptr) {
        throw std::invalid_argument("Area de destino nao encontrada!");
    }

    if (dynamic_cast<AreaQuarentena*>(destino) != nullptr) {
        throw std::runtime_error("Animais so entram na quarentena pelo menu de quarentena!");
    }

    destino->adicionarAnimal(a, silencioso);
}

ConsumoRacao Farm::calcularConsumoRacaoDiarioFazenda() {
    return calcularResumoDiarioFazenda().sacos;
}

int Farm::listarFazendasDoUsuario(User* proprietario) {
    if (proprietario == nullptr) throw std::invalid_argument("Proprietario invalido!");

    std::ifstream arqFaz("./data/fazendas.txt");
    if (!arqFaz.is_open()) {
        std::cout << "Nenhuma fazenda cadastrada para este usuario.\n";
        return 0;
    }

    std::string idDono = proprietario->getId();
    std::string donoLido, nomeLido, locLida, areaAtualLida;
    int baixasLidas, diaLido, proxIdLido;
    double caixaLido, lucroLido, prejuizoLido;
    int contador = 0;

    while (arqFaz >> donoLido >> nomeLido >> locLida >> areaAtualLida
                  >> baixasLidas >> caixaLido >> lucroLido >> prejuizoLido >> diaLido >> proxIdLido) {
        std::string donoFmt = formatarTextoFarmCarregar(donoLido);
        if (donoFmt == idDono) {
            contador++;
            std::string nomeFmt = formatarTextoFarmCarregar(nomeLido);
            std::string locFmt = formatarTextoFarmCarregar(locLida);
            std::cout << "[" << contador << "] " << nomeFmt
                      << " | Localizacao: " << locFmt
                      << " | Dia: " << diaLido << "\n";
        }
    }

    arqFaz.close();

    if (contador == 0) {
        std::cout << "Nenhuma fazenda cadastrada para este usuario.\n";
    }

    return contador;
}

bool Farm::existeFazendaDoUsuario(User* proprietario, const std::string& nomeFazenda) {
    if (proprietario == nullptr) throw std::invalid_argument("Proprietario invalido!");

    std::ifstream arqFaz("./data/fazendas.txt");
    if (!arqFaz.is_open()) {
        return false;
    }

    std::string idDono = proprietario->getId();
    std::string donoLido, nomeLido, locLida, areaAtualLida;
    int baixasLidas, diaLido, proxIdLido;
    double caixaLido, lucroLido, prejuizoLido;

    while (arqFaz >> donoLido >> nomeLido >> locLida >> areaAtualLida
                  >> baixasLidas >> caixaLido >> lucroLido >> prejuizoLido >> diaLido >> proxIdLido) {
        std::string donoFmt = formatarTextoFarmCarregar(donoLido);
        std::string nomeFmt = formatarTextoFarmCarregar(nomeLido);
        if (donoFmt == idDono && nomeFmt == nomeFazenda) {
            arqFaz.close();
            return true;
        }
    }

    arqFaz.close();
    return false;
}

// =====================================================================================
// DESGASTE DO PASTO: (uma linha: dono fazenda area pontos)
// =====================================================================================


void Farm::salvarQuarentena() const {
    if (proprietario == nullptr) return;
    const std::string idDono = proprietario->getId();
    const std::string caminho = "./data/quarentena.txt";
    const std::string caminhoTemp = "./data/quarentena_temp.txt";

    std::filesystem::create_directories("./data");
    std::ifstream leitura(caminho);
    std::ofstream temp(caminhoTemp);
    if (!temp.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario da quarentena.");
    }

    try {
        temp << std::setprecision(10);
        // preserva as linhas das outras fazendas
        if (leitura.is_open()) {
            std::string linha;
            while (std::getline(leitura, linha)) {
                std::istringstream iss(linha);
                std::string donoLido, fazendaLida;
                if (!(iss >> donoLido >> fazendaLida)) continue;
                bool ehDestaFazenda = formatarTextoFarmCarregar(donoLido) == idDono &&
                                      formatarTextoFarmCarregar(fazendaLida) == nome;
                if (!ehDestaFazenda) temp << linha << "\n";
            }
            leitura.close();
        }

        for (int i = 0; i < qtdAreas; i++) {
            AreaQuarentena* q = dynamic_cast<AreaQuarentena*>(area[i]);
            if (q == nullptr) continue;
            temp << formatarTextoFarmSalvar(idDono) << " "
                 << formatarTextoFarmSalvar(nome) << " "
                 << formatarTextoFarmSalvar(q->getNomeArea()) << " "
                 << q->getNivelBioseguranca() << " "
                 << formatarTextoFarmSalvar(q->getCrmvResponsavel()) << " "
                 << q->getCustoDiarioIsolamento() << " "
                 << q->getQtdPacientes();
            q->escreverFichas(temp);
            temp << "\n";
        }
    } catch (...) {
        if (leitura.is_open()) leitura.close();
        temp.close();
        std::remove(caminhoTemp.c_str());
        throw;
    }

    temp.close();
    std::remove(caminho.c_str());
    std::rename(caminhoTemp.c_str(), caminho.c_str());
}

// roda DEPOIS de carregar os animais: a ficha so e restaurada se o animal ja estiver na area
void Farm::carregarFichasQuarentena() {
    if (proprietario == nullptr) return;
    const std::string idDono = proprietario->getId();

    std::ifstream arq("./data/quarentena.txt");
    if (!arq.is_open()) return;

    std::string linha;
    while (std::getline(arq, linha)) {
        std::istringstream iss(linha);
        std::string donoLido, fazendaLida, areaLida, crmvLido;
        int nivelLido, qtdFichas;
        double custoLido;
        if (!(iss >> donoLido >> fazendaLida >> areaLida >> nivelLido >> crmvLido >> custoLido >> qtdFichas)) continue;

        if (formatarTextoFarmCarregar(donoLido) != idDono || formatarTextoFarmCarregar(fazendaLida) != nome) continue;

        AreaQuarentena* q = dynamic_cast<AreaQuarentena*>(buscarArea(formatarTextoFarmCarregar(areaLida)));
        if (q == nullptr) continue;

        for (int i = 0; i < qtdFichas; i++) {
            if (!q->lerFicha(iss)) break;
        }
    }
}

// garante que "animal em quarentena" e "ficha na area de quarentena" sempre andem juntos,
// inclusive em arquivos salvos antes de a quarentena ser persistida
void Farm::reconciliarQuarentena() {
    std::string areaPadrao = "";
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] != nullptr && dynamic_cast<AreaQuarentena*>(area[i]) == nullptr) {
            areaPadrao = area[i]->getNomeArea();
            break;
        }
    }

    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] == nullptr) continue;
        AreaQuarentena* q = dynamic_cast<AreaQuarentena*>(area[i]);
        Animal** rebanho = area[i]->getRebanho();
        const int qtd = area[i]->getQtdAnimais();

        for (int j = 0; j < qtd; j++) {
            Animal* a = rebanho[j];
            if (a == nullptr) continue;

            if (q == nullptr) {
                if (a->getQuarentena()) {
                    a->setQuarentena(false);
                    std::cout << "Aviso: animal '" << a->getId() << "' estava marcado em quarentena fora da area de quarentena; marca removida.\n";
                }
            } else if (!q->possuiFicha(a->getId())) {
                // sem ficha nao ha origem nem prazo: cria uma ficha ja liberada para o animal poder receber alta
                q->restaurarFicha(a->getId(), "ficha recuperada", areaPadrao, 0, 0.0);
                std::cout << "Aviso: animal '" << a->getId() << "' estava na quarentena sem ficha; ficha recuperada (pronto para alta).\n";
            }
        }
    }
}

void Farm::salvarHistoricos() const {
    if (proprietario == nullptr) return;
    const std::string idDono = proprietario->getId();
    const std::string caminho = "./data/historico_sanitario.txt";
    const std::string caminhoTemp = "./data/historico_sanitario_temp.txt";

    std::filesystem::create_directories("./data");
    std::ifstream leitura(caminho);
    std::ofstream temp(caminhoTemp);
    if (!temp.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario do historico sanitario.");
    }

    try {
        temp << std::setprecision(10);
        // preserva as linhas das outras fazendas
        if (leitura.is_open()) {
            std::string linha;
            while (std::getline(leitura, linha)) {
                std::istringstream iss(linha);
                std::string donoLido, fazendaLida;
                if (!(iss >> donoLido >> fazendaLida)) continue;
                bool ehDestaFazenda = formatarTextoFarmCarregar(donoLido) == idDono &&
                                      formatarTextoFarmCarregar(fazendaLida) == nome;
                if (!ehDestaFazenda) temp << linha << "\n";
            }
            leitura.close();
        }

        // grava apenas os animais desta fazenda que possuem historico sanitario
        for (int i = 0; i < qtdAreas; i++) {
            if (area[i] == nullptr) continue;
            Animal** rebanho = area[i]->getRebanho();
            const int qtd = area[i]->getQtdAnimais();
            for (int j = 0; j < qtd; j++) {
                Animal* a = rebanho[j];
                if (a == nullptr || !a->temHistorico()) continue;
                const int qtdReg = a->getHistorico().get_QuantidadeAtual();
                if (qtdReg <= 0) continue;

                temp << formatarTextoFarmSalvar(idDono) << " "
                     << formatarTextoFarmSalvar(nome) << " "
                     << formatarTextoFarmSalvar(a->getId()) << " "
                     << qtdReg;
                a->getHistorico().escreverRegistros(temp);
                temp << "\n";
            }
        }
    } catch (...) {
        if (leitura.is_open()) leitura.close();
        temp.close();
        std::remove(caminhoTemp.c_str());
        throw;
    }

    temp.close();
    std::remove(caminho.c_str());
    std::rename(caminhoTemp.c_str(), caminho.c_str());
}

void Farm::carregarHistoricos() {
    if (proprietario == nullptr) return;
    const std::string idDono = proprietario->getId();

    std::ifstream arq("./data/historico_sanitario.txt");
    if (!arq.is_open()) return;

    std::string linha;
    while (std::getline(arq, linha)) {
        std::istringstream iss(linha);
        std::string donoLido, fazendaLida, idAnimalLido;
        int qtdReg;
        if (!(iss >> donoLido >> fazendaLida >> idAnimalLido >> qtdReg)) continue;

        if (formatarTextoFarmCarregar(donoLido) != idDono ||
            formatarTextoFarmCarregar(fazendaLida) != nome) {
            continue;
        }

        Animal* animal = encontrarAnimalOpcional(formatarTextoFarmCarregar(idAnimalLido));
        if (animal == nullptr) continue;

        for (int i = 0; i < qtdReg; i++) {
            if (!animal->getHistorico().lerRegistro(iss)) break;
        }
    }
}

void Farm::salvarDesgastePasto() const {
    if (proprietario == nullptr) return;
    const std::string idDono = proprietario->getId();
    const std::string caminho = "./data/desgaste_pasto.txt";
    const std::string caminhoTemp = "./data/desgaste_pasto_temp.txt";

    std::filesystem::create_directories("./data");
    std::ifstream leitura(caminho);
    std::ofstream temp(caminhoTemp);
    if (!temp.is_open()) {
        throw std::runtime_error("Falha ao criar arquivo temporario de desgaste do pasto.");
    }

    try {
        temp << std::setprecision(10);
        if (leitura.is_open()) {
            std::string donoLido, fazendaLida, areaLida;
            double pontos;
            while (leitura >> donoLido >> fazendaLida >> areaLida >> pontos) {
                bool ehDestaFazenda = formatarTextoFarmCarregar(donoLido) == idDono &&
                                      formatarTextoFarmCarregar(fazendaLida) == nome;
                if (!ehDestaFazenda) {
                    temp << donoLido << " " << fazendaLida << " " << areaLida << " " << pontos << "\n";
                }
            }
            leitura.close();
        }
        // so grava as areas que realmente tem desgaste acumulado (arquivo pequeno)
        for (int i = 0; i < qtdAreas; i++) {
            if (area[i] != nullptr && area[i]->getPontosDesgastePasto() > 0.0) {
                temp << formatarTextoFarmSalvar(idDono) << " "
                     << formatarTextoFarmSalvar(nome) << " "
                     << formatarTextoFarmSalvar(area[i]->getNomeArea()) << " "
                     << area[i]->getPontosDesgastePasto() << "\n";
            }
        }
    } catch (...) {
        if (leitura.is_open()) leitura.close();
        temp.close();
        std::remove(caminhoTemp.c_str());
        throw;
    }

    temp.close();
    std::remove(caminho.c_str());
    std::rename(caminhoTemp.c_str(), caminho.c_str());
}

void Farm::carregarDesgastePasto() {
    if (proprietario == nullptr) return;
    std::ifstream leitura("./data/desgaste_pasto.txt");
    if (!leitura.is_open()) return; // dados antigos, sem desgaste acumulado

    const std::string idDono = proprietario->getId();
    std::string donoLido, fazendaLida, areaLida;
    double pontos;
    while (leitura >> donoLido >> fazendaLida >> areaLida >> pontos) {
        if (formatarTextoFarmCarregar(donoLido) == idDono && formatarTextoFarmCarregar(fazendaLida) == nome) {
            Area* a = buscarArea(formatarTextoFarmCarregar(areaLida));
            if (a != nullptr) {
                a->setPontosDesgastePasto(pontos);
            }
        }
    }
}

// =====================================================================================
// MOTOR DO TEMPO
// =====================================================================================

int Farm::getDiaAtualSimulacao() const { return diaAtualSimulacao; }
double Farm::getSaldoCaixa() const { return saldoCaixa; }

namespace {
    const int DIAS_POR_MES = 30;                // mesma convencao do resto do sistema: 30 dias = 1 mes de idade
    const int IDADE_DESMAME_MESES = 7;          // mesma regra de Bezerro::realizarDesmame
    const int IDADE_PROMOCAO_MESES = 12;        // mesma regra de Bezerro::atingiuIdadeAdulta
    const int MAX_CHECKPOINTS = 12;             // linhas da linha do tempo (igualmente espacadas)
    const int MAX_EVENTOS_PASTO = 64;           // mudancas de estado de pasto guardadas para o relatorio
    const int DIAS_MINIMOS_LINHA_DO_TEMPO = 14; // abaixo disso so o resumo final
    const int QTD_TIPOS_RACAO = 3;              // engorda, avulsa e recria (contrato do User)

    // Quanto do preco da saca de racao acompanha o dolar (milho/soja/farelo sao commodities dolarizadas).
    // 1.0 = o preco da saca sobe/desce na mesma proporcao do dolar; 0.5 = metade. Ajuste aqui se preferir.
    const double PARTICIPACAO_DOLAR_NA_RACAO = 1.0;

    // Reajusta o preco das sacas durante a simulacao e RESTAURA os valores originais ao sair, mesmo se uma
    // excecao for lancada no meio (o preco cadastrado do usuario nunca fica alterado).
    class AjustePrecoRacao {
    private:
        SacaRacao** racoes;
        double original[QTD_TIPOS_RACAO];
    public:
        AjustePrecoRacao(SacaRacao** r, double fator) : racoes(r) {
            for (int i = 0; i < QTD_TIPOS_RACAO; i++) {
                original[i] = (racoes[i] != nullptr) ? racoes[i]->preco : 0.0;
                if (racoes[i] != nullptr) racoes[i]->preco = original[i] * fator;
            }
        }
        ~AjustePrecoRacao() {
            for (int i = 0; i < QTD_TIPOS_RACAO; i++) {
                if (racoes[i] != nullptr) racoes[i]->preco = original[i];
            }
        }
        AjustePrecoRacao(const AjustePrecoRacao&) = delete;
        AjustePrecoRacao& operator=(const AjustePrecoRacao&) = delete;

        // preco ORIGINAL (cadastrado) da saca com esse nome
        double precoOriginal(const char* nomeRacao) const {
            for (int i = 0; i < QTD_TIPOS_RACAO; i++) {
                if (racoes[i] != nullptr && racoes[i]->name == nomeRacao) return original[i];
            }
            return 0.0;
        }
        // preco em vigor (ja reajustado pelo dolar)
        double precoVigente(const char* nomeRacao) const {
            for (int i = 0; i < QTD_TIPOS_RACAO; i++) {
                if (racoes[i] != nullptr && racoes[i]->name == nomeRacao) return racoes[i]->preco;
            }
            return 0.0;
        }
    };

    struct FotoRebanho {
        int animais = 0;
        double pesoTotal = 0.0;
        double idadeTotalMeses = 0.0;
        int aptosDesmame = 0;
        int aptosPromocao = 0;
        int prontosAbate = 0;
        int areasSuperlotadas = 0;
        double pesoMedio() const { return animais > 0 ? pesoTotal / animais : 0.0; }
        double idadeMedia() const { return animais > 0 ? idadeTotalMeses / animais : 0.0; }
    };

    struct Checkpoint {
        int dia = 0;
        double saldo = 0.0;
        double resultadoAcumulado = 0.0;
        double pesoMedio = 0.0;
        int animais = 0;
        int areasSuperlotadas = 0;
        int pastosDegradados = 0;
    };

    struct EventoPasto {
        int dia = 0;
        std::string area;
        std::string de;
        std::string para;
        double lotacao = 0.0;
    };

    struct ResultadoSimulacao {
        int diaInicial = 0;
        int diaFinal = 0;
        int qtdDias = 0;
        double saldoInicial = 0.0;
        double saldoFinal = 0.0;
        double receita = 0.0;      // so o que entrou no caixa (leite)
        double valorizacao = 0.0;  // ganho de peso do rebanho no periodo (fora do caixa)
        double gasto = 0.0;
        double lucroDiarioFinal = 0.0;
        ConsumoRacao sacas;
        double gastoRacao = 0.0;          // com o dolar atualizado
        double gastoRacaoSemDolar = 0.0;  // com o preco cadastrado
        CenarioDolar dolar;
        double fatorDolar = 1.0;
        EventosRebanho eventosRebanho;
        FotoRebanho inicio;
        FotoRebanho fim;
        const Checkpoint* checkpoints = nullptr;
        int qtdCheckpoints = 0;
        const EventoPasto* eventos = nullptr;
        int qtdEventos = 0;
        int eventosNaoListados = 0;
    };

    FotoRebanho fotografarRebanho(Area** areas, int qtdAreas) {
        FotoRebanho foto;
        for (int i = 0; i < qtdAreas; i++) {
            if (areas[i] == nullptr) continue;
            if (areas[i]->calcularLotacaoArea() > 100.0) foto.areasSuperlotadas++;

            Animal** rebanho = areas[i]->getRebanho();
            const int qtd = areas[i]->getQtdAnimais();
            for (int j = 0; j < qtd; j++) {
                Animal* a = rebanho[j];
                if (a == nullptr) continue;
                foto.animais++;
                foto.pesoTotal += a->getPeso();
                foto.idadeTotalMeses += a->getIdadeMeses();

                if (Bezerro* bezerro = dynamic_cast<Bezerro*>(a)) {
                    if (!bezerro->getDesmamado() && bezerro->getIdadeMeses() >= IDADE_DESMAME_MESES) foto.aptosDesmame++;
                    if (bezerro->getIdadeMeses() >= IDADE_PROMOCAO_MESES) foto.aptosPromocao++;
                } else if (Boicorte* boi = dynamic_cast<Boicorte*>(a)) {
                    if (boi->prontoAbate()) foto.prontosAbate++;
                }
            }
        }
        return foto;
    }

    void imprimirRelatorioSimulacao(const ResultadoSimulacao& r) {
        const std::ios_base::fmtflags flagsAntes = std::cout.flags();
        const std::streamsize precisaoAntes = std::cout.precision();
        std::cout << std::fixed << std::setprecision(2);

        std::cout << "\n=================== AVANCO DE TEMPO CONCLUIDO ===================\n";
        std::cout << "Periodo simulado: dia " << r.diaInicial << " -> dia " << r.diaFinal
                  << " (" << r.qtdDias << (r.qtdDias == 1 ? " dia" : " dias") << ")\n";

        std::cout << "\n--- FINANCEIRO ---\n";
        std::cout << "Receita do periodo (leite): R$ " << r.receita << "\n";
        std::cout << "Gasto do periodo:           R$ " << r.gasto << "\n";
        std::cout << "Resultado de caixa:         R$ " << (r.receita - r.gasto) << "\n";
        std::cout << "Valorizacao do rebanho (ganho de peso, vira dinheiro so na venda): R$ " << r.valorizacao << "\n";
        std::cout << "Caixa: R$ " << r.saldoInicial << " -> R$ " << r.saldoFinal << "\n";
        std::cout << "Resultado diario no ultimo dia: R$ " << r.lucroDiarioFinal << "/dia\n";
        if (r.saldoFinal < 0.0) {
            if (r.lucroDiarioFinal > 0.0) {
                std::cout << "Caixa negativo: no ritmo final, faltam ~" << static_cast<int>(-r.saldoFinal / r.lucroDiarioFinal + 0.999)
                          << " dias para voltar ao zero.\n";
            } else {
                std::cout << "ALERTA: caixa negativo e operacao diaria sem lucro. Revise o rebanho e a lotacao.\n";
            }
        }

        std::cout << "\n--- CONSUMO DE RACAO NO PERIODO ---\n";
        std::cout << "Sacas de Racao Engorda: " << r.sacas.engorda << "\n";
        std::cout << "Sacas de Racao Avulsa:  " << r.sacas.avulsa << "\n";
        std::cout << "Sacas de Racao Recria:  " << r.sacas.recria << "\n";
        std::cout << "Custo total de racao:   R$ " << r.gastoRacao << "\n";

        std::cout << "\n--- DOLAR ---\n";
        if (r.dolar.valido()) {
            std::cout << "Cotacao de referencia (cadastro): R$ " << std::setprecision(4) << r.dolar.referencia << "\n";
            std::cout << "Cotacao atualizada (API):         R$ " << r.dolar.atual
                      << std::setprecision(2) << " (" << (r.dolar.variacao() >= 0 ? "+" : "") << (r.dolar.variacao() * 100.0) << "%)\n";
            std::cout << "Preco da racao reajustado em " << ((r.fatorDolar - 1.0) * 100.0) << "% (participacao do dolar: "
                      << (PARTICIPACAO_DOLAR_NA_RACAO * 100.0) << "%)\n";
            std::cout << "Efeito do dolar na racao no periodo: R$ " << (r.gastoRacao - r.gastoRacaoSemDolar)
                      << " (custo sem reajuste: R$ " << r.gastoRacaoSemDolar << ")\n";
            std::cout << "Caixa final em US$: " << (r.saldoFinal / r.dolar.atual)
                      << " | Resultado do periodo em US$: " << ((r.receita - r.gasto) / r.dolar.atual) << "\n";
        } else {
            std::cout << "Cotacao do dolar indisponivel: custos simulados SEM ajuste cambial.\n";
        }

        std::cout << "\n--- EVENTOS DO REBANHO ---\n";
        std::cout << "Partos: " << r.eventosRebanho.partos << " | Coberturas: " << r.eventosRebanho.coberturas
                  << " | Desmames: " << r.eventosRebanho.desmames << " | Promocoes: " << r.eventosRebanho.promocoes << "\n";
        std::cout << "Bois vendidos na meta de abate: " << r.eventosRebanho.vendas
                  << " (R$ " << r.eventosRebanho.valorVendas << ", ja somados ao caixa)\n";

        std::cout << "\n--- REBANHO ---\n";
        std::cout << "Animais: " << r.inicio.animais << " -> " << r.fim.animais << "\n";
        std::cout << "Peso medio: " << r.inicio.pesoMedio() << " kg -> " << r.fim.pesoMedio() << " kg\n";
        std::cout << "Idade media: " << r.inicio.idadeMedia() << " -> " << r.fim.idadeMedia() << " meses\n";

        std::cout << "\n--- PASTOS ---\n";
        if (r.qtdEventos == 0) {
            std::cout << "Nenhum pasto mudou de estado.\n";
        } else {
            for (int i = 0; i < r.qtdEventos; i++) {
                std::cout << "ALERTA: dia " << r.eventos[i].dia << " - pasto '" << r.eventos[i].area << "' degradou de "
                          << r.eventos[i].de << " para " << r.eventos[i].para << " (lotacao " << r.eventos[i].lotacao << "%)\n";
            }
            if (r.eventosNaoListados > 0) {
                std::cout << "... e mais " << r.eventosNaoListados << " mudanca(s) de estado nao listadas.\n";
            }
        }
        if (r.fim.areasSuperlotadas > 0) {
            std::cout << "Areas superlotadas no fim da simulacao: " << r.fim.areasSuperlotadas
                      << " (lotacao acima de 100% degrada o pasto e aumenta o gasto de racao).\n";
        }

        if (r.fim.aptosDesmame > 0 || r.fim.aptosPromocao > 0 || r.fim.prontosAbate > 0) {
            std::cout << "\n--- ALERTAS DE MANEJO ---\n";
            if (r.fim.aptosDesmame > 0) {
                std::cout << r.fim.aptosDesmame << " bezerro(s) com idade para desmame (>= " << IDADE_DESMAME_MESES << " meses).\n";
            }
            if (r.fim.aptosPromocao > 0) {
                std::cout << r.fim.aptosPromocao << " bezerro(s) com idade para promocao (>= " << IDADE_PROMOCAO_MESES << " meses).\n";
            }
            if (r.fim.prontosAbate > 0) {
                std::cout << r.fim.prontosAbate << " boi(s) de corte na meta de abate.\n";
            }
        }

        if (r.qtdDias >= DIAS_MINIMOS_LINHA_DO_TEMPO && r.qtdCheckpoints > 0) {
            std::cout << "\n--- LINHA DO TEMPO ---\n";
            std::cout << std::left << std::setw(7) << "Dia" << std::right << std::setw(16) << "Caixa (R$)"
                      << std::setw(18) << "Resultado (R$)" << std::setw(12) << "Peso medio"
                      << std::setw(10) << "Animais" << std::setw(11) << "Lotados" << std::setw(12) << "Degradados" << "\n";
            for (int i = 0; i < r.qtdCheckpoints; i++) {
                const Checkpoint& c = r.checkpoints[i];
                std::cout << std::left << std::setw(7) << c.dia << std::right << std::setw(16) << c.saldo
                          << std::setw(18) << c.resultadoAcumulado << std::setw(12) << c.pesoMedio
                          << std::setw(10) << c.animais << std::setw(11) << c.areasSuperlotadas
                          << std::setw(12) << c.pastosDegradados << "\n";
            }
        }
        std::cout << "================================================================\n";

        std::cout.flags(flagsAntes);
        std::cout.precision(precisaoAntes);
    }
}

namespace {
    const double PESO_NASCIMENTO_SIMULADO = 35.0; // kg, mesmo peso padrao de nascimento do score

    // sexo do bezerro sem sorteio: depende so da mae e de quantos filhos ela ja teve, entao simular
    // 1x30 dias ou 30x1 dia da o mesmo rebanho (e os testes podem prever o resultado)
    char sexoDoProximoFilho(const Vaca* mae) {
        int soma = mae->getQtdFilhos();
        const std::string id = mae->getId();
        for (std::string::size_type i = 0; i < id.size(); i++) {
            soma += static_cast<unsigned char>(id[i]);
        }
        return (soma % 2 == 0) ? 'F' : 'M';
    }
}

/* Venda em lote (motor do tempo). Para cada animal faz o mesmo que o venderAnimal: preco sugerido, custo
 investido, registro de baixa e caixa. A diferenca e o "tem vinculo genealogico?": em vez de varrer o rebanho
 inteiro a cada venda, os IDs citados como pai/mae (de vivos e de ancestrais) e como touro de vaca prenha sao
 ordenados UMA vez e consultados por busca binaria. O arquivo do tipo e reescrito uma vez e a limpeza de
 ancestrais roda uma vez no fim (o venderAnimal fazia as duas coisas a cada animal). */
double Farm::venderLote(Animal** animais, Area** areasDosAnimais, int qtd) {
    if (qtd <= 0) return 0.0;
    if (proprietario == nullptr) {
        throw std::runtime_error("Proprietario nao definido na fazenda!");
    }

    // 1) IDs citados por alguem (pai, mae ou touro de prenhez), ordenados para busca binaria
    const int totalVivos = getQuantidadeTotalAnimais();
    std::unique_ptr<std::string[]> citados(new std::string[3 * totalVivos + 2 * qtdAncestrais + 1]);
    int qtdCitados = 0;
    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] == nullptr) continue;
        Animal** rebanho = area[i]->getRebanho();
        const int n = area[i]->getQtdAnimais();
        for (int j = 0; j < n; j++) {
            if (rebanho[j] == nullptr) continue;
            if (!rebanho[j]->getPai().empty()) citados[qtdCitados++] = rebanho[j]->getPai();
            if (!rebanho[j]->getMae().empty()) citados[qtdCitados++] = rebanho[j]->getMae();
            Vaca* v = dynamic_cast<Vaca*>(rebanho[j]);
            if (v != nullptr && v->getPrenha() && !v->getIdTouroPai().empty()) citados[qtdCitados++] = v->getIdTouroPai();
        }
    }
    for (int i = 0; i < qtdAncestrais; i++) {
        if (!ancestrais[i].getIdPai().empty()) citados[qtdCitados++] = ancestrais[i].getIdPai();
        if (!ancestrais[i].getIdMae().empty()) citados[qtdCitados++] = ancestrais[i].getIdMae();
    }
    std::sort(citados.get(), citados.get() + qtdCitados);

    // 2) cada venda: mesmas contas do venderAnimal
    std::unique_ptr<std::string[]> idsVendidos(new std::string[qtd]);
    std::unique_ptr<std::string[]> tiposVendidos(new std::string[qtd]);
    double total = 0.0;
    for (int k = 0; k < qtd; k++) {
        Animal* animal = animais[k];
        const std::string id = animal->getId();
        const std::string tipo = animal->getTipo();
        const double valorVenda = animal->calcularValorVendaSugerido(arrobaDeReferencia(animal, proprietario),
                                                                     proprietario->getPrecoLeite());
        const double custoInvestido = estimarCustoInvestido(animal, areasDosAnimais[k]);

        const bool temVinculo = !animal->getPai().empty() || !animal->getMae().empty() || animal->getQtdFilhos() > 0
                             || std::binary_search(citados.get(), citados.get() + qtdCitados, id);
        if (temVinculo) {
            animal->calcularScoreBase();
            registrarAncestralDeAnimal(animal, "vendido");
        }

        delete areasDosAnimais[k]->extrairAnimal(id);
        idsVendidos[k] = id;
        tiposVendidos[k] = tipo;

        saldoCaixa += valorVenda;
        lucroAcumuladoVendas += valorVenda;
        adicionarBaixaNaLista(new RegistroBaixa(id, tipo, VENDA, valorVenda, custoInvestido, diaAtualSimulacao));
        qtdBaixas++;
        total += valorVenda;
    }

    // 3) arquivos (uma reescrita por tipo) e limpeza de ancestrais (uma vez)
    const char* const TIPOS[] = {"vaca", "touro", "boicorte", "bezerro"};
    std::unique_ptr<std::string[]> idsDoTipo(new std::string[qtd]);
    for (int t = 0; t < 4; t++) {
        int n = 0;
        for (int k = 0; k < qtd; k++) {
            if (tiposVendidos[k] == TIPOS[t]) idsDoTipo[n++] = idsVendidos[k];
        }
        Area::removerAnimaisDoArquivo(TIPOS[t], idsDoTipo.get(), n);
    }
    limpezaDeAncestrais();
    return total;
}

/* Eventos que mudam o rebanho. Primeiro so ANOTA (numa passada), depois aplica: vender, parir ou promover
 no meio da passada mexeria no vetor que esta sendo percorrido. Ordem: desmame (na propria passada, nao muda o
 vetor) -> vendas -> partos -> promocoes (so quando vira o mes) -> coberturas. Os scores sao recalculados antes
 de vender e de promover, para o preco e o destino nao dependerem de quando a ultima simulacao terminou. */
void Farm::aplicarEventosDoDia(EventosRebanho& eventos, bool completouMes) {
    const int total = getQuantidadeTotalAnimais();
    if (total == 0) return;

    std::unique_ptr<Animal*[]> bois(new Animal*[total]);      // na meta de abate
    std::unique_ptr<Area*[]> areasDosBois(new Area*[total]);
    std::unique_ptr<Vaca*[]> maes(new Vaca*[total]);          // gestacao completa
    std::unique_ptr<Area*[]> areasDasMaes(new Area*[total]);
    std::unique_ptr<Vaca*[]> vacasAptas(new Vaca*[total]);
    std::unique_ptr<Touro*[]> touros(new Touro*[total]);
    int qtdVenda = 0, qtdParto = 0, qtdAptas = 0, qtdTouros = 0;
    bool haPromocao = false;

    for (int i = 0; i < qtdAreas; i++) {
        if (area[i] == nullptr) continue;
        Animal** rebanho = area[i]->getRebanho();
        const int qtd = area[i]->getQtdAnimais();
        for (int j = 0; j < qtd; j++) {
            Animal* a = rebanho[j];
            if (a == nullptr) continue;

            if (Vaca* v = dynamic_cast<Vaca*>(a)) {
                if (v->prontaParaParir()) {
                    maes[qtdParto] = v;
                    areasDasMaes[qtdParto++] = area[i];
                }
                else if (v->aptaParaCobertura()) vacasAptas[qtdAptas++] = v;
            } else if (Touro* t = dynamic_cast<Touro*>(a)) {
                if (!t->getQuarentena() && t->getIdadeMeses() >= 15) touros[qtdTouros++] = t;
            } else if (Boicorte* b = dynamic_cast<Boicorte*>(a)) {
                if (b->prontoAbate() && !b->getQuarentena() && !b->emCarencia()) {
                    bois[qtdVenda] = b;
                    areasDosBois[qtdVenda++] = area[i];
                }
            } else if (Bezerro* bz = dynamic_cast<Bezerro*>(a)) {
                if (!bz->getDesmamado() && bz->getIdadeMeses() >= IDADE_DESMAME_MESES && bz->realizarDesmame()) {
                    eventos.desmames++;
                }
                if (completouMes && bz->podeSerPromovido()) haPromocao = true;
            }
        }
    }

    // vendas: boi na meta de abate vai a venda pelo valor sugerido (o dinheiro entra no caixa pelo venderAnimal)
    if (qtdVenda > 0) {
        recalcularScoresGeneticos();
        eventos.valorVendas += venderLote(bois.get(), areasDosBois.get(), qtdVenda);
        eventos.vendas += qtdVenda;
    }

    // partos: o bezerro nasce na area da mae (se ela estiver na quarentena, na area de origem dela)
    for (int k = 0; k < qtdParto; k++) {
        Vaca* mae = maes[k];
        std::string areaNascimento = areasDasMaes[k]->getNomeArea();
        if (AreaQuarentena* q = dynamic_cast<AreaQuarentena*>(areasDasMaes[k])) {
            areaNascimento = q->getAreaOrigem(mae->getId());
            if (buscarArea(areaNascimento) == nullptr) continue; // sem area de origem: o parto espera a alta
        }
        registrarNascimento(mae->getId(), areaNascimento, sexoDoProximoFilho(mae), PESO_NASCIMENTO_SIMULADO, "", true);
        eventos.partos++;
    }

    // promocoes: aos 12 meses o bezerro vira adulto no destino recomendado (vaca, touro ou boi de corte)
    if (haPromocao) {
        recalcularScoresGeneticos();
        for (int i = 0; i < qtdAreas; i++) {
            if (area[i] != nullptr) {
                eventos.promocoes += area[i]->promoverAnimal(false, true);
            }
        }
    }

    // coberturas: cada vaca apta tenta os touros na ordem; parentesco proximo bloqueia e passa para o proximo
    for (int k = 0; k < qtdAptas && qtdTouros > 0; k++) {
        for (int t = 0; t < qtdTouros; t++) {
            try {
                touros[t]->cobrirFemea(vacasAptas[k]);
                registrarAncestralDeAnimal(touros[t], "ativo");
                eventos.coberturas++;
                break;
            } catch (const std::runtime_error&) {
                // parentesco ou outra restricao: tenta o proximo touro
            }
        }
    }
}

void Farm::avancarDiaSimulacao(int qtdDias, const CenarioDolar& dolar) {
    if (qtdDias < 1 || qtdDias > MAX_DIAS_SIMULACAO) {
        throw std::invalid_argument("Informe entre 1 e " + std::to_string(MAX_DIAS_SIMULACAO) + " dias.");
    }
    if (proprietario == nullptr) {
        throw std::runtime_error("Proprietario nao definido na fazenda!");
    }
    SacaRacao** racoes = proprietario->getRelatorioRacao();
    if (racoes == nullptr) {
        throw std::runtime_error("Precos de racao nao configurados!");
    }

    // o preco da racao so fica reajustado ENQUANTO a simulacao roda; o destrutor restaura o cadastro
    const double fatorDolar = dolar.fatorRacao(PARTICIPACAO_DOLAR_NA_RACAO);
    AjustePrecoRacao ajuste(racoes, fatorDolar);

    ResultadoSimulacao r;
    r.diaInicial = diaAtualSimulacao;
    r.qtdDias = qtdDias;
    r.saldoInicial = saldoCaixa;
    r.dolar = dolar;
    r.fatorDolar = fatorDolar;
    r.inicio = fotografarRebanho(area, qtdAreas);

    Checkpoint checkpoints[MAX_CHECKPOINTS];
    EventoPasto eventos[MAX_EVENTOS_PASTO];
    int qtdCheckpoints = 0;
    int qtdEventos = 0;
    int eventosNaoListados = 0;
    int totalDegradacoes = 0;
    const int totalCheckpoints = (qtdDias < MAX_CHECKPOINTS) ? qtdDias : MAX_CHECKPOINTS;

    for (int dia = 1; dia <= qtdDias; dia++) {
        // 1) o relogio anda
        diaAtualSimulacao++;

        // 2) UMA passada por area: financeiro e consumo (estado do INICIO do dia, ja com o preco da racao
        //    reajustado) -> desgaste do pasto -> biologia. As areas sao independentes, entao fazer tudo de uma
        //    area antes de passar para a proxima da o mesmo resultado de antes, sem varrer o rebanho 4 vezes
        const double precoLeite = proprietario->getPrecoLeite();
        const double arrobaBoi = proprietario->getCotacaoArrobaBoi();
        const double arrobaVaca = proprietario->getCotacaoArrobaVaca();
        SacaRacao** relatorio = proprietario->getRelatorioRacao();
        const bool completouMes = (diaAtualSimulacao % DIAS_POR_MES == 0);
        ResumoDiario resumoDia;

        for (int i = 0; i < qtdAreas; i++) {
            if (area[i] == nullptr) continue;

            // 2a) financeiro e consumo (so o leite entra no caixa; ganho de peso vira valorizacao do rebanho)
            area[i]->acumularResumoDiario(resumoDia, precoLeite, arrobaBoi, arrobaVaca, relatorio);

            // 2b) pasto: areas lotadas desgastam; o estado pode cair (e a capacidade cai junto)
            const std::string estadoAntes = area[i]->getEstadoPasto();
            const double lotacaoAntes = area[i]->calcularLotacaoArea();
            if (area[i]->atualizarDesgastePastoDia()) {
                totalDegradacoes++;
                if (qtdEventos < MAX_EVENTOS_PASTO) {
                    eventos[qtdEventos].dia = diaAtualSimulacao;
                    eventos[qtdEventos].area = area[i]->getNomeArea();
                    eventos[qtdEventos].de = estadoAntes;
                    eventos[qtdEventos].para = area[i]->getEstadoPasto();
                    eventos[qtdEventos].lotacao = lotacaoAntes;
                    qtdEventos++;
                } else {
                    eventosNaoListados++;
                }
            }

            // 2c) biologia e sanidade: cada animal sabe crescer do seu jeito (polimorfismo)
            Animal** rebanho = area[i]->getRebanho();
            const int qtd = area[i]->getQtdAnimais();
            for (int j = 0; j < qtd; j++) {
                if (rebanho[j] != nullptr) {
                    rebanho[j]->avancarUmDia(completouMes);
                }
            }
        }

        // 3) caixa e acumulados do periodo
        const double receitaDia = resumoDia.receitaCaixa;
        const double gastoDia = resumoDia.gasto;
        const ConsumoRacao& consumoDia = resumoDia.sacos;
        saldoCaixa += receitaDia - gastoDia;
        r.receita += receitaDia;
        r.valorizacao += resumoDia.valorizacao;
        r.gasto += gastoDia;
        r.lucroDiarioFinal = receitaDia - gastoDia;
        r.sacas.engorda += consumoDia.engorda;
        r.sacas.avulsa += consumoDia.avulsa;
        r.sacas.recria += consumoDia.recria;
        r.gastoRacao += consumoDia.engorda * ajuste.precoVigente("Racao Engorda")
                      + consumoDia.avulsa * ajuste.precoVigente("Racao Avulsa")
                      + consumoDia.recria * ajuste.precoVigente("Racao Recria");
        r.gastoRacaoSemDolar += consumoDia.engorda * ajuste.precoOriginal("Racao Engorda")
                              + consumoDia.avulsa * ajuste.precoOriginal("Racao Avulsa")
                              + consumoDia.recria * ajuste.precoOriginal("Racao Recria");

        //quarentena: so as fichas andam (a carencia ja avancou acima, em Animal::avancarUmDia)
        for (int i = 0; i < qtdAreas; i++) {
            AreaQuarentena* quarentena = dynamic_cast<AreaQuarentena*>(area[i]);
            if (quarentena != nullptr) {
                quarentena->avancarDia();
            }
        }

        // 3b) eventos do rebanho: partos, coberturas, desmames, promocoes e vendas (depois da passada do dia)
        aplicarEventosDoDia(r.eventosRebanho, completouMes);

        // 4) linha do tempo: pontos igualmente espaçados, o ultimo e sempre o ultimo dia
        if (qtdCheckpoints < totalCheckpoints && dia == ((qtdCheckpoints + 1) * qtdDias) / totalCheckpoints) {
            const FotoRebanho foto = fotografarRebanho(area, qtdAreas);
            Checkpoint& c = checkpoints[qtdCheckpoints++];
            c.dia = diaAtualSimulacao;
            c.saldo = saldoCaixa;
            c.resultadoAcumulado = r.receita - r.gasto;
            c.pesoMedio = foto.pesoMedio();
            c.animais = foto.animais;
            c.areasSuperlotadas = foto.areasSuperlotadas;
            c.pastosDegradados = totalDegradacoes;
        }
    }
    recalcularScoresGeneticos();

    r.diaFinal = diaAtualSimulacao;
    r.saldoFinal = saldoCaixa;
    r.fim = fotografarRebanho(area, qtdAreas);
    r.checkpoints = checkpoints;
    r.qtdCheckpoints = qtdCheckpoints;
    r.eventos = eventos;
    r.qtdEventos = qtdEventos;
    r.eventosNaoListados = eventosNaoListados;
    imprimirRelatorioSimulacao(r);
}