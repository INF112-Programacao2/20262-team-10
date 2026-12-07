#ifndef ANIMAL_HPP
#define ANIMAL_HPP

#include <string>
#include "sacaRacao.hpp"
#include "snapshotancestral.hpp"
#include "historico.hpp"
#include "medicamento.hpp"

/**
 * @file animal.hpp
 * @brief Classe base abstrata de todos os animais da fazenda.
 */

/**
 * @brief Classe base abstrata de todos os animais da fazenda.
 *
 * Guarda os dados comuns (identificacao, peso, idade, genealogia, sanidade e score genetico) e define,
 * por metodos virtuais puros, o que cada categoria (Vaca, Touro, Boicorte, Bezerro) calcula do seu jeito:
 * gasto, receita, consumo de racao e valor de venda. O Motor do Tempo usa avancarUmDia() de forma
 * polimorfica.
 */
class Animal {
protected:
    std::string _id, estadoSaude, temperamento;
    char sexo;
    double peso;
    int idadeMeses, qtdFilhos, qtdVacinas;
    bool EmQuarentena;
    std::string idPai;
    std::string idMae;
    std::string* idFilhos;
    HistoricoSanitario* historico;

    // Score genetico e valor de mercado
    double pesoNascimento;
    double ganhoMedioPeso;
    double scoreBase;             // 0 a 100
    double ajusteDescendentes;
    double scoreGenetico;
    double valorVendaSugerido;

    Animal();
    /** @brief Troca espacos por '_' (e vazio por "_") para gravar em arquivo separado por espacos. */
    std::string formatarTextoSalvar(std::string texto) const;
    /** @brief Desfaz formatarTextoSalvar(): '_' volta a ser espaco e "_" volta a ser vazio. */
    std::string formatarTextoCarregar(std::string texto) const;
    /** @brief Escreve os campos comuns a todos os animais no inicio da linha do arquivo. */
    void escreverBase(std::ofstream& out) const;
    /** @brief Le os campos comuns gravados por escreverBase(). @return false se faltar algum campo */
    bool carregarBase(std::ifstream& in);

    /**
     * @brief Indicador produtivo da categoria em relacao a uma referencia (usado no score base).
     * @param razao recebe a producao / referencia (ex.: litros de leite / 20)
     * @return false se a categoria nao tem indicador produtivo
     */
    virtual bool obterRazaoProducao(double& razao) const;
    /**
     * @brief Soma kg ao peso sem ultrapassar o teto (quem ja esta acima do teto nao perde peso).
     * @param kg quanto ganhar
     * @param teto peso maximo da categoria
     */
    void ganharPeso(double kg, double teto);
    /** @brief Recalcula o ganho medio de vida (kg/dia) a partir do peso e da idade atuais. */
    void atualizarGanhoMedioPeso();

public:
    /**
     * @brief Cria um animal recem-nascido (idade 0).
     * @param id identificador unico
     * @param s sexo ('M' ou 'F')
     * @param p peso em kg
     */
    Animal(std::string id, char s, double p);

    Animal(const Animal&) = delete;
    Animal& operator=(const Animal&) = delete;

    /**
     * @brief Cria um animal ja existente (ex.: animal comprado ou importado).
     * @param id identificador unico
     * @param s sexo ('M' ou 'F')
     * @param p peso em kg
     * @param iM idade em meses
     * @param qtdF quantidade de filhos
     * @param qtdV quantidade de vacinas ja aplicadas
     * @param filhosIniciais vetor com os IDs dos filhos (qtdF posicoes) ou nullptr
     */
    Animal(std::string id, char s, double p, int iM, int qtdF,
           int qtdV, std::string* filhosIniciais = nullptr);

    /**
     * @brief Gasto diario do animal (racao e, no bezerro, leite).
     * @param precoLeite preco do litro de leite
     * @param relatorioRacao as 3 sacas de racao cadastradas pelo usuario
     * @return gasto em reais por dia (sem o fator de superlotacao, aplicado pela Area)
     */
    virtual double calcularGastoDiario(double precoLeite, SacaRacao** relatorioRacao) = 0;
    /**
     * @brief Receita diaria do animal: leite (vaca) ou valorizacao pelo ganho de peso (boi e bezerro).
     * @param valorMercado preco do leite (vaca) ou da arroba (boi e bezerro)
     * @return valor em reais por dia (0 em quarentena)
     */
    virtual double calcularReceitaDiaria(double valorMercado) = 0;
    /**
     * @brief Calcula e guarda o valor de venda sugerido, ja com o fator genetico.
     * @param precoArroba preco da arroba
     * @param precoLeite preco do litro de leite (usado pela vaca)
     * @return valor sugerido em reais
     */
    virtual double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) = 0;
    /** @return nome do tipo de racao que o animal come ("" se nao come racao, ex.: bezerro mamando) */
    virtual std::string getTipoRacao() const = 0;
    /**
     * @brief Sacas de racao consumidas por dia.
     * @param relatorioRacao as 3 sacas de racao cadastradas pelo usuario
     * @return quantidade de sacas por dia (sem o fator de superlotacao)
     */
    virtual double calcularSacosDiarios(SacaRacao** relatorioRacao) const = 0;
    /** @brief Grava (ou atualiza) o animal no arquivo da sua categoria em ./data. */
    virtual void salvarEmArquivo() = 0;
    /** @brief Escreve a linha completa do animal (base + campos da categoria). */
    virtual void escreverLinhaArquivo(std::ofstream& out) const = 0;
    virtual ~Animal();
    bool temHistorico() const;
    /** @return historico sanitario do animal (criado na primeira chamada) */
    HistoricoSanitario& getHistorico();
    /**
     * @brief Aplica um medicamento (respeitando o intervalo entre doses).
     * @param m medicamento aplicado
     * @param dia dia da simulacao
     * @return true se a dose foi registrada (vacinas somam em qtdVacinas)
     */
    bool aplicarMedicamento(const Medicamento& m, int dia);
    /** @return true se alguma dose ainda esta em carencia (o animal nao pode ser vendido) */
    bool emCarencia() const;
    /** @brief Passa um dia no historico sanitario (a carencia diminui). */
    void avancarDiaSanitario();
    /**
     * @brief Avanca um dia simulado (Motor do Tempo). Cada categoria acrescenta suas regras.
     *
     * A base faz o comum a todos: a cada mes completo soma um mes de idade e recalcula o ganho medio,
     * e a carencia sanitaria diminui um dia.
     * @param completouMes true no dia em que se completam 30 dias
     */
    virtual void avancarUmDia(bool completouMes);
    /**
     * @brief Passa o historico sanitario de outro animal para este (usado na promocao).
     * @param outro animal de origem (fica sem historico)
     */
    void transferirHistoricoDe(Animal& outro);

    /** @name Getters */
    ///@{
    std::string getId() const;                ///< identificador unico
    std::string getEstadoSaude() const;       ///< estado de saude
    std::string getTemperamento() const;      ///< temperamento
    char getSexo() const;                     ///< 'M' ou 'F'
    double getPeso() const;                   ///< peso em kg
    int getIdadeMeses() const;                ///< idade em meses
    int getQtdFilhos() const;                 ///< quantidade de filhos
    int getQtdvacinas() const;                ///< quantidade de vacinas aplicadas
    bool getQuarentena() const;               ///< true se esta em quarentena
    std::string getPai() const;               ///< ID do pai ("" se desconhecido)
    std::string getMae() const;               ///< ID da mae ("" se desconhecida)
    std::string* getFilhos() const;           ///< vetor com os IDs dos filhos (getQtdFilhos() posicoes)
    double getPesoNascimento() const;         ///< peso ao nascer em kg (0 se desconhecido)
    double getGanhoMedioPeso() const;         ///< ganho medio de peso em kg/dia
    double getScoreBase() const;              ///< score base (0 a 100)
    double getAjusteDescendentes() const;     ///< ajuste do score pelos descendentes
    double getScoreGenetico() const;          ///< score genetico final (0 a 100)
    double getValorVendaSugerido() const;     ///< ultimo valor de venda calculado

    ///@}

    /** @name Setters */
    ///@{
    void setIdPai(std::string idPai);                 ///< define o pai
    void setIdMae(std::string idMae);                 ///< define a mae
    void setPesoNascimento(double p);                 ///< define o peso ao nascer
    void setAjusteDescendentes(double pontos);        ///< define o ajuste pelos descendentes
    void setValorVendaSugerido(double valor);         ///< define o valor de venda sugerido
    void adicionarFilho(const std::string& idFilho);  ///< acrescenta um filho (ignora repetidos e vazio)
    void setQuarentena(bool estaEmQuarentena);        ///< marca ou desmarca a quarentena
    ///@}

    /**
     * @brief Registra uma pesagem e atualiza o ganho medio de peso.
     * @param novoPeso peso medido em kg (maior que zero)
     * @param novaIdadeMeses idade na pesagem em meses
     * @throw std::invalid_argument se o peso ou a idade forem invalidos
     */
    virtual void registrarPesagem(double novoPeso, int novaIdadeMeses);
    /**
     * @brief Calcula o score base (0 a 100) a partir de peso, ganho de peso e producao.
     * @return o score base calculado (tambem guardado no animal)
     */
    double calcularScoreBase();
    /**
     * @brief Recalcula o score genetico considerando os ancestrais e os descendentes.
     * @param qtdAncestrais quantos ancestrais conhecidos foram encontrados (poucos geram penalidade)
     * @param ajusteAncestrais soma do efeito dos ancestrais (limitada a um teto)
     */
    void recalcularScoreGenetico(int qtdAncestrais, double ajusteAncestrais);
    /** @return multiplicador do preco pelo score: 0,85 + 0,003 x score (1,0 se ainda nao ha score) */
    double getFatorPrecoGenetico() const;
    /** @brief Copia peso ao nascer, ganho, scores e valor de venda de outro animal. */
    void copiarDadosGeneticosDe(const Animal& outro);
    /** @brief Copia saude, temperamento, quarentena, pais, filhos e dados geneticos (usado na promocao). */
    void copiarEstadoParaPromocao(const Animal& outro);

    /**
     * @brief Cria um registro plano para a tabela compartilhada de ancestrais.
     * @param status situacao a registrar (ex.: "ativo", "vendido")
     * @return o registro do animal
     */
    SnapshotAncestral criarSnapshot(const std::string& status = "ativo") const;

    /** @return nome da categoria: "vaca", "touro", "boicorte" ou "bezerro" */
    virtual std::string getTipo() const = 0;
    /** @return true se o animal ja pode ser promovido a outra categoria (so o bezerro aos 12 meses) */
    virtual bool podeSerPromovido() const = 0;

    /** @brief Imprime a ficha resumida do animal. */
    virtual void imprimirFichaParcial() const = 0;

};

#endif
