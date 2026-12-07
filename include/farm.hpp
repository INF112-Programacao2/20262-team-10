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

/**
 * @file farm.hpp
 * @brief Fazenda: areas, rebanho, genealogia, financeiro e o Motor do Tempo.
 */

/**
 * @brief Cenario cambial de uma simulacao.
 *
 * Quem chama (a main) consulta a cotacao na API e passa aqui; a Farm nao acessa a rede.
 * Se qualquer um dos dois valores for invalido (<= 0), a simulacao roda sem ajuste cambial.
 */
struct CenarioDolar {
    double referencia = 0.0; ///< cotacao em que o preco da saca de racao foi cadastrado (a salva no User)
    double atual = 0.0;      ///< cotacao de hoje (consultada na API, nao e salva)

    /** @return true se as duas cotacoes forem positivas */
    bool valido() const { return referencia > 0.0 && atual > 0.0; }
    /** @return variacao do dolar (ex.: 0,20 = +20%); 0 se o cenario for invalido */
    double variacao() const { return valido() ? atual / referencia - 1.0 : 0.0; }
    /**
     * @brief Multiplicador do preco da racao: 1 + participacao x variacao do dolar.
     * @param participacao quanto do preco da racao acompanha o dolar (1,0 = tudo)
     * @return fator aplicado ao preco das sacas durante a simulacao
     */
    double fatorRacao(double participacao) const { return 1.0 + participacao * variacao(); }
};

/**
 * @brief Eventos que o Motor do Tempo aplica sozinho no rebanho (contados para o relatorio da simulacao).
 */
struct EventosRebanho {
    int partos = 0;           ///< bezerros nascidos
    int coberturas = 0;       ///< vacas cobertas
    int desmames = 0;         ///< bezerros desmamados
    int promocoes = 0;        ///< bezerros promovidos a adulto
    int vendas = 0;           ///< bois vendidos na meta de abate
    double valorVendas = 0.0; ///< total recebido nessas vendas (ja somado ao caixa)
};

class AreaQuarentena;

/**
 * @brief Agrega areas, animais, ancestrais e o financeiro da fazenda.
 *
 * E a fachada usada pela main: cadastro e busca de areas e animais, compra, venda e morte, quarentena,
 * genealogia e score genetico, relatorios, persistencia em ./data e o Motor do Tempo
 * (avancarDiaSimulacao()).
 */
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
        /**
         * @brief Cria uma fazenda vazia (dia 0, caixa zerado).
         * @param nome nome da fazenda
         * @param localizacao cidade/localizacao
         * @param proprietario usuario dono (usado nas cotacoes e na persistencia)
         */
        Farm(std::string nome, std::string localizacao, User* proprietario);
        Farm(const Farm&) = delete;
        Farm& operator=(const Farm&) = delete;
        ~Farm();

        /** @brief Maior periodo aceito numa simulacao: 1825 dias (5 anos). */
        static constexpr int MAX_DIAS_SIMULACAO = 1825;
        /**
         * @brief Motor do Tempo: avanca a simulacao por N dias.
         *
         * Todo dia: financeiro e consumo de racao (so o leite entra no caixa; o ganho de peso vira valorizacao
         * do rebanho), desgaste do pasto, crescimento e sanidade de cada animal, fichas da quarentena e os
         * eventos do rebanho (partos, coberturas, desmames, promocoes e venda dos bois na meta). No fim recalcula
         * os scores e imprime o relatorio do periodo. O preco da racao fica reajustado pelo dolar so durante a
         * simulacao.
         * @param dias quantidade de dias (1 a MAX_DIAS_SIMULACAO)
         * @param dolar cenario cambial (invalido = sem reajuste da racao)
         * @throw std::invalid_argument se dias estiver fora do intervalo
         * @throw std::runtime_error se o proprietario ou os precos de racao nao estiverem definidos
         */
        void avancarDiaSimulacao(int dias, const CenarioDolar& dolar = CenarioDolar());
        /** @return dia atual da simulacao (0 antes da primeira) */
        int getDiaAtualSimulacao() const;
        /** @return saldo de caixa em reais (so dinheiro real: leite, vendas, compras e gastos) */
        double getSaldoCaixa() const;

        /**
         * @brief Tudo do dia (receita de caixa, valorizacao, gasto e sacas) numa passada so pelo rebanho.
         * @return resumo do dia da fazenda inteira
         * @throw std::runtime_error se o proprietario nao estiver definido
         */
        ResumoDiario calcularResumoDiarioFazenda();
        /** @return gasto diario da fazenda em reais */
        double calcularGastoTotalDiarioFazenda();
        /** @return receita diaria que entra no caixa (leite) */
        double calcularReceitaCaixaDiaria();
        /** @return valorizacao diaria do rebanho pelo ganho de peso (fora do caixa; vira dinheiro na venda) */
        double calcularValorizacaoDiariaRebanho();
        /** @return lucro de caixa do dia: leite - gastos */
        double calcularLucroGeralDiario();
        /** @return sacas de racao por dia, por tipo */
        ConsumoRacao calcularConsumoRacaoDiarioFazenda();
        /** @brief Imprime caixa, resultado diario, valorizacao do rebanho, baixas e quantos dias faltam para empatar. */
        void emitirRelatorioBreakEvenEVendas();
        /**
         * @brief Registra a compra de um animal: coloca na area e debita o caixa.
         * @param animalComprado animal comprado (a fazenda passa a ser dona)
         * @param nomeArea area de destino
         * @param valorCompra valor pago
         * @throw std::invalid_argument se o animal for nulo ou o valor negativo
         */
        void comprarAnimal(Animal* animalComprado, const std::string& nomeArea, double valorCompra);
        /**
         * @brief Vende um animal: credita o caixa, registra a baixa e tira o animal da fazenda.
         * @param id ID do animal
         * @param precoNegociado preco combinado; 0 usa o valor sugerido pela categoria
         * @return valor da venda
         * @throw std::runtime_error se o animal estiver em quarentena ou em carencia
         */
        double venderAnimal(std::string id, double precoNegociado = 0.0);
        /**
         * @brief Registra a morte de um animal: o custo investido vira prejuizo e o animal sai da fazenda.
         * @param id ID do animal
         */
        void registrarMorte(std::string id);
        /**
         * @brief Aplica um medicamento e debita o custo da dose do caixa.
         * @param idAnimal ID do animal
         * @param med medicamento
         * @return true se a dose foi aplicada
         */
        bool aplicarMedicamentoNoAnimal(const std::string& idAnimal, const Medicamento& med);
        /** @return total gasto com medicamentos */
        double getGastoAcumuladoMedicamentos() const;
        /** @brief Imprime todas as baixas (vendas e mortes). */
        void exibirBaixas() const;

        /** @return a area com esse nome, ou nullptr */
        Area* buscarArea(const std::string& nomeArea) const;
        /** @brief Imprime as areas da fazenda. */
        void listarAreas() const;
        /** @return nome da area selecionada no menu */
        std::string getAreaAtual() const;
        /**
         * @brief Adiciona uma area (a fazenda passa a ser dona).
         * @param a area nova
         * @param silencioso true para nao imprimir mensagens
         * @throw std::invalid_argument se for nula
         * @throw std::runtime_error se ja existir area com o mesmo nome
         */
        void adicionarArea(Area* a, bool silencioso = false);
        /** @brief Grava a fazenda, as areas, os animais, os ancestrais e o financeiro em ./data. */
        void salvarFazenda();
        /**
         * @brief Carrega uma fazenda do usuario de ./data.
         * @param proprietario usuario dono
         * @param nomeFazenda nome da fazenda ("" = a primeira do usuario)
         * @return a fazenda (quem chama vira dono) ou nullptr se nao existir
         */
        static Farm* carregarFazenda(User* proprietario, std::string nomeFazenda = "");
        /**
         * @brief Remove uma area vazia.
         * @param a area a remover
         * @throw std::runtime_error se ainda houver animais nela ou ela nao for desta fazenda
         */
        void removerArea(Area* a);
        /** @brief Seleciona a area pelo nome. @throw std::runtime_error se nao existir */
        void selecionarArea(std::string n);
        /**
         * @brief Procura um animal em todas as areas.
         * @param id ID do animal
         * @return o animal
         * @throw std::out_of_range se nao existir
         */
        Animal* buscarAnimalGlobal(std::string id);
        /** @return a area onde o animal esta, ou nullptr */
        Area* buscarAreaDoAnimal(const std::string& id) const;
        /**
         * @brief Move um animal para outra area (quarentena so pelo menu de quarentena).
         * @return true se transferiu
         * @throw std::invalid_argument se o animal ou a area nao existirem
         * @throw std::runtime_error se o destino for a quarentena ou ja tiver o mesmo ID
         */
        bool transferirAnimalEntreAreas(std::string idAnimal, std::string nomeArea);
        /**
         * @brief Move varios animais para a mesma area.
         * @param ids vetor com os IDs
         * @param qtdAnimais quantidade de IDs
         * @param areaDestino nome da area de destino
         * @return true se transferiu
         */
        bool transferirLoteDeAnimaisEntreAreas(std::string* ids, int qtdAnimais, std::string areaDestino);
        /** @return a area de quarentena da fazenda, ou nullptr se nao houver */
        AreaQuarentena* buscarAreaQuarentena() const;
        /**
         * @brief Envia um animal para a quarentena pelo periodo informado.
         * @param motivo motivo do isolamento
         * @param idAnimal ID do animal
         * @param dias dias de isolamento
         * @return true se enviou
         * @throw std::runtime_error se ja estiver em quarentena ou nao houver area de quarentena
         */
        bool enviarParaQuarentena(std::string motivo, std::string idAnimal, int dias);
        /**
         * @brief Libera um animal da quarentena e o devolve a area de origem.
         * @return true se liberou
         * @throw std::runtime_error se nao estiver em quarentena, faltarem dias ou a area de origem nao existir mais
         */
        bool liberarDaQuarentena(std::string idAnimal);
        /**
         * @brief Promove os bezerros aptos de todas as areas.
         * @param confirmar true para perguntar Y/N a cada bezerro
         * @return quantos foram promovidos
         */
        int promoverAnimalGlobal(bool confirmar = true);
        /**
         * @brief Registra o nascimento: cria o bezerro, liga pai e mae, calcula o score e faz o parto da mae.
         * @param idFemea ID da vaca (precisa estar prenha)
         * @param nomeArea area do bezerro (nao pode ser a quarentena)
         * @param sexo 'M' ou 'F'
         * @param peso peso ao nascer em kg
         * @param id ID do bezerro ("" gera um automatico)
         * @param silencioso true para nao imprimir a mensagem de animal adicionado (o Motor do Tempo resume no relatorio)
         * @return ID do bezerro
         * @throw std::invalid_argument para dados invalidos
         * @throw std::runtime_error se a vaca nao estiver prenha ou a area for a quarentena
         */
        std::string registrarNascimento(const std::string& idFemea, const std::string& nomeArea, char sexo, double peso, std::string id = "", bool silencioso = false);
        /**
         * @brief Coloca um animal numa area (fora da quarentena), conferindo se o ID e unico na fazenda.
         * @param nomeArea area de destino
         * @param a animal (a fazenda passa a ser dona)
         * @param silencioso true para nao imprimir mensagens
         * @throw std::invalid_argument se o animal for nulo ou a area nao existir
         * @throw std::runtime_error se o ID ja existir ou o destino for a quarentena
         */
        void adicionarAnimalNaArea(const std::string& nomeArea, Animal* a, bool silencioso = false);
        /**
         * @brief Gera o proximo ID livre com o prefixo do tipo (VC, TR, BC, BZ).
         * @param tipo "vaca", "touro", "boicorte" ou "bezerro"
         * @return ID ainda nao usado na fazenda
         */
        std::string gerarProximoId(const std::string& tipo);
        /**
         * @brief Cobertura manual: o touro cobre a vaca (com as validacoes de Vaca::emprenhar).
         * @throw std::invalid_argument se os IDs nao forem de um touro e de uma vaca
         */
        void realizarCobertura(const std::string& idMacho, const std::string& idFemea);
        /** @brief Recalcula o score genetico de todo o rebanho (ancestrais, descendentes) e os valores de venda. */
        void recalcularScoresGeneticos();
        /** @brief Recalcula o valor de venda sugerido de todos os animais com as cotacoes do usuario. */
        void recalcularValoresVenda();
        /** @brief Imprime os N animais de maior score genetico. */
        void listarTopAnimaisPorScore(int quantidade);
        /** @brief Imprime os N animais de maior valor de venda sugerido. */
        void listarTopAnimaisPorValorVenda(int quantidade);
        /** @brief Imprime rebanho, financeiro do dia (caixa e valorizacao), consumo de racao e alertas. */
        void emitirRelatorioOperacional();
        /** @brief Imprime os alertas: caixa negativo, prejuizo diario, superlotacao, desmame, promocao, abate, carencia e quarentena. */
        void emitirAlertas();

        /** @name Ancestrais compartilhados */
        ///@{
        /** @brief Le a tabela de ancestrais de ./data/ancestrais.txt. */
        void carregarAncestrais();
        /** @brief Grava a tabela de ancestrais. */
        void salvarAncestrais() const;
        /** @brief Insere o registro ou atualiza o ja existente com o mesmo ID. */
        void registrarOuAtualizarAncestral(const SnapshotAncestral& snap);
        /** @brief Registra (ou atualiza) o animal na tabela de ancestrais com a situacao informada. */
        void registrarAncestralDeAnimal(Animal* a, const std::string& status = "ativo");
        /** @brief Marca um animal que saiu do rebanho; so fica na tabela se tiver vinculo genealogico. */
        void marcarAncestralRemovido(const std::string& id, const std::string& status = "removido");
        /** @brief Remove da tabela os ancestrais que nao estao ligados a nenhum animal vivo. */
        void limpezaDeAncestrais();
        /** @return o registro do ancestral com esse ID, ou nullptr */
        const SnapshotAncestral* buscarAncestral(const std::string& id) const;
        /**
         * @brief Imprime os ancestrais de um animal.
         * @param idAnimal ID do animal (vivo ou registrado)
         * @param maxGeracoes quantas geracoes subir (-1 = todas)
         */
        void exibirAncestrais(const std::string& idAnimal, int maxGeracoes = -1) const;
        /** @brief Imprime os filhos de um animal. */
        void exibirFilhos(const std::string& idAnimal) const;
        ///@}

        /** @return quantidade de animais em todas as areas (recontada a cada chamada) */
        int getQuantidadeTotalAnimais();
        /** @return animais por categoria somando todas as areas */
        ContagemRebanho getContagemGlobalPorTipo() const;

        /** @brief Imprime as fazendas do usuario. @return quantas existem */
        static int listarFazendasDoUsuario(User* proprietario);
        /** @return true se o usuario ja tem uma fazenda com esse nome */
        static bool existeFazendaDoUsuario(User* proprietario, const std::string& nomeFazenda);
};

#endif