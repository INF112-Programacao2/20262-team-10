#ifndef FARM_HPP
#define FARM_HPP

#include <iostream>
#include <string>
#include "animal.hpp"
#include "area.hpp"
#include "user.hpp"
#include "sacaRacao.hpp"
#include "snapshotancestral.hpp"
#include "registroBaixa.hpp"

// variacao do dolar usada no preco da racao
struct CenarioDolar {
    double referencia = 0.0;
    double atual = 0.0;

    bool valido() const { return referencia > 0.0 && atual > 0.0; }
    double variacao() const { return valido() ? atual / referencia - 1.0 : 0.0; }
    double fatorRacao(double participacao) const { return 1.0 + participacao * variacao(); }
};

// eventos do rebanho em um dia de simulacao
struct EventosRebanho {
    int partos = 0;
    int coberturas = 0;
    int desmames = 0;
    int promocoes = 0;
    int vendas = 0;
    double valorVendas = 0.0;
};

class AreaQuarentena;

// fazenda: areas, rebanho, financeiro e persistencia
class Farm{
    private:
        // identificadores
        std::string nome;
        std::string localizacao;
        std::string areaAtual;
        User* proprietario;
        Area** area;
        int proximoIdAnimal;
        int qtdAreas;

        // registro compartilhado de ancestrais
        SnapshotAncestral* ancestrais;
        int qtdAncestrais;
        int capacidadeAncestrais;

        // resumo de dados
        int qtdTotalDeAnimais;
        int qtdBaixas;

        // lista das baixas (vendas e mortes) e gasto com medicamentos; salvos em ./data/financeiro.txt
        RegistroBaixa** baixas;
        int qtdBaixasLista;
        int capacidadeBaixas;
        double gastoAcumuladoMedicamentos;

        // setor financeiro
        double saldoCaixa;
        double lucroAcumuladoVendas;
        double prejuizoAcumuladoMortes;

        // simulacao futura
        int diaAtualSimulacao;

        Animal* encontrarAnimalOpcional(const std::string& identificador) const;
        // media do score base de todos os animais
        double calcularMediaScoreBase() const;
        int coletarAnimaisVivosOrdenados(Animal** destino);
        void atualizarAncestraisComVinculo(Animal** vivos, int qtdVivos);
        void sincronizarFilhosNosPais(Animal** vivos, int qtdVivos);
        void calcularAjusteDeDescendentes(Animal** vivos, int qtdVivos, double mediaRebanho, double* ajusteDesc) const;
        void aplicarScoresFinais(Animal** vivos, int qtdVivos, double mediaRebanho, const double* ajusteDesc);
        // desgaste do pasto fica num arquivo auxiliar para nao mudar o formato de areas.txt
        void salvarDesgastePasto() const;
        void carregarDesgastePasto();
        // configuracao e fichas da quarentena
        void salvarQuarentena() const;
        // historico sanitario dos animais
        void salvarHistoricos() const;
        void carregarHistoricos();
        void carregarFichasQuarentena();
        void reconciliarQuarentena();
        void carregarFinanceiro();
        void salvarFinanceiro() const;
        void adicionarBaixaNaLista(RegistroBaixa* baixa);
        double estimarCustoInvestido(Animal* a, Area* areaDoAnimal);

        // motor do tempo: partos, coberturas, desmames, promocoes e vendas do dia (roda DEPOIS da passada do dia)
        void aplicarEventosDoDia(EventosRebanho& eventos, bool completouMes);
        // mesmo efeito de venderAnimal(id, 0.0) em cada animal, sem varrer o rebanho a cada venda; devolve o total
        double venderLote(Animal** animais, Area** areasDosAnimais, int qtd);

    public:
        Farm(std::string nome, std::string localizacao, User* proprietario);
        Farm(const Farm&) = delete;
        Farm& operator=(const Farm&) = delete;
        ~Farm();

        static constexpr int MAX_DIAS_SIMULACAO = 1825;
        // motor do tempo
        void avancarDiaSimulacao(int dias, const CenarioDolar& dolar = CenarioDolar());
        int getDiaAtualSimulacao() const;
        double getSaldoCaixa() const;

        // resumo financeiro e de consumo do dia
        ResumoDiario calcularResumoDiarioFazenda();
        double calcularGastoTotalDiarioFazenda();
        double calcularReceitaCaixaDiaria();
        double calcularValorizacaoDiariaRebanho();
        double calcularLucroGeralDiario();
        ConsumoRacao calcularConsumoRacaoDiarioFazenda();
        void emitirRelatorioBreakEvenEVendas();
        // compra, venda, morte e medicamentos
        void comprarAnimal(Animal* animalComprado, const std::string& nomeArea, double valorCompra);
        double venderAnimal(std::string id, double precoNegociado = 0.0);
        void registrarMorte(std::string id);
        bool aplicarMedicamentoNoAnimal(const std::string& idAnimal, const Medicamento& med);
        double getGastoAcumuladoMedicamentos() const;
        void exibirBaixas() const;

        // areas e movimentacao do rebanho
        Area* buscarArea(const std::string& nomeArea) const;
        void listarAreas() const;
        std::string getAreaAtual() const;
        void adicionarArea(Area* a, bool silencioso = false);
        // persistencia
        void salvarFazenda();
        static Farm* carregarFazenda(User* proprietario, std::string nomeFazenda = "");
        void removerArea(Area* a);
        void selecionarArea(std::string n);
        Animal* buscarAnimalGlobal(std::string id);
        Area* buscarAreaDoAnimal(const std::string& id) const;
        bool transferirAnimalEntreAreas(std::string idAnimal, std::string nomeArea);
        bool transferirLoteDeAnimaisEntreAreas(std::string* ids, int qtdAnimais, std::string areaDestino);
        AreaQuarentena* buscarAreaQuarentena() const;
        bool enviarParaQuarentena(std::string motivo, std::string idAnimal, int dias);
        bool liberarDaQuarentena(std::string idAnimal);
        int promoverAnimalGlobal(bool confirmar = true);
        std::string registrarNascimento(const std::string& idFemea, const std::string& nomeArea, char sexo, double peso, std::string id = "", bool silencioso = false);
        void adicionarAnimalNaArea(const std::string& nomeArea, Animal* a, bool silencioso = false);
        std::string gerarProximoId(const std::string& tipo);
        void realizarCobertura(const std::string& idMacho, const std::string& idFemea);
        void recalcularScoresGeneticos();
        void recalcularValoresVenda();
        void listarTopAnimaisPorScore(int quantidade);
        void listarTopAnimaisPorValorVenda(int quantidade);
        void emitirRelatorioOperacional();
        void emitirAlertas();

        // ancestrais compartilhados
        void carregarAncestrais();
        void salvarAncestrais() const;
        void registrarOuAtualizarAncestral(const SnapshotAncestral& snap);
        void registrarAncestralDeAnimal(Animal* a, const std::string& status = "ativo");
        void marcarAncestralRemovido(const std::string& id, const std::string& status = "removido");
        void limpezaDeAncestrais();
        const SnapshotAncestral* buscarAncestral(const std::string& id) const;
        void exibirAncestrais(const std::string& idAnimal, int maxGeracoes = -1) const;
        void exibirFilhos(const std::string& idAnimal) const;

        // consultas do rebanho
        int getQuantidadeTotalAnimais();
        ContagemRebanho getContagemGlobalPorTipo() const;

        // utilidades estaticas de fazenda
        static int listarFazendasDoUsuario(User* proprietario);
        static bool existeFazendaDoUsuario(User* proprietario, const std::string& nomeFazenda);
};

#endif