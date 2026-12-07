#ifndef AREA_HPP
#define AREA_HPP

#include <iostream>
#include <string>
#include "animal.hpp"
#include "sacaRacao.hpp"

/**
 * @file area.hpp
 * @brief Pasto/area da fazenda e o rebanho que esta nela.
 */

using std::string;

/**
 * @brief Contagem de animais por categoria em uma area.
 */
struct ContagemRebanho {
    int vacas = 0;      ///< quantidade de vacas
    int touros = 0;     ///< quantidade de touros
    int boisCorte = 0;  ///< quantidade de bois de corte
    int bezerros = 0;   ///< quantidade de bezerros

    /** @return soma de todas as categorias */
    int total() const {
        return vacas + touros + boisCorte + bezerros;
    }
};

/**
 * @brief Resumo financeiro e de consumo de UM dia, somado area por area em uma unica passada pelo rebanho.
 */
struct ResumoDiario {
    double receitaCaixa = 0.0; ///< leite das vacas: entra no saldo de caixa
    double valorizacao = 0.0;  ///< ganho de peso de boi de corte e bezerro: fica fora do caixa
    double gasto = 0.0;        ///< racao (com fator de superlotacao), leite dos bezerros e custos extras da area
    ConsumoRacao sacos;        ///< sacas por tipo de racao (com fator de superlotacao)
};

/**
 * @brief Representa um pasto/area da fazenda e o rebanho.
 *
 * A capacidade maxima depende do estado do pasto (cabecas por hectare: seco 0,5; ruim 1; intermediario 2;
 * bom 3; muito bom 4). Acima de 100% de lotacao o consumo de racao sobe (fator de superlotacao) e, no Motor
 * do Tempo, o pasto se desgasta ate cair de nivel.
 */
class Area {
    protected:
        string nome;
        string estadoPasto; // seco, ruim, intermediario, bom, muito bom
        double area; // em hectares
        int capacidadeMaxima;
        Animal** rebanho;
        int qtdAtualDeAnimais;
        double pontosDesgastePasto; // pontos acumulados de desgaste do pasto (0 a 100)
        void atualizarCapacidadeMaxima();

    public:
        /**
         * @brief Cria uma area vazia.
         * @param nome nome da area
         * @param estadoPasto "seco", "ruim", "intermediario", "bom" ou "muito bom"
         * @param area tamanho em hectares (maior que zero)
         * @throw std::runtime_error se o tamanho nao for positivo
         * @throw std::invalid_argument se o estado do pasto for invalido
         */
        Area(string nome, string estadoPasto, double area);
        Area(const Area&) = delete;
        Area& operator=(const Area&) = delete;
        /** @brief Libera a area e todos os animais dela. */
        virtual ~Area();

        /** @return lotacao em % (animais / capacidade maxima x 100) */
        double calcularLotacaoArea() const;
        /** @return fator de penalidade por superlotacao: lotacao / 100 acima de 100%, limitado a 2,0 (1,0 se nao lotada) */
        virtual double calcularFatorSuperlotacao() const;
        /**
         * @brief Desgaste do pasto (Motor do Tempo, uma vez por dia). Lotacao acima de 100% soma pontos;
         * abaixo disso o pasto descansa. Com 60 pontos o estado cai um nivel.
         * @return true se o pasto mudou de estado hoje
         */
        bool atualizarDesgastePastoDia();
        /**
         * @brief Sacas de racao por dia de um animal desta area, com o fator de superlotacao.
         * @param id ID do animal
         * @param relatorioRacoes as 3 sacas de racao cadastradas
         * @return sacas por dia
         * @throw std::runtime_error se o animal nao estiver na area
         */
        double getSacoGastoIndividual(string id, SacaRacao** relatorioRacoes);
        /**
         * @brief Sacas de racao por dia da area inteira, por tipo, com o fator de superlotacao.
         * @param relatorioRacoes as 3 sacas de racao cadastradas
         * @return consumo por tipo de racao
         */
        ConsumoRacao getSacosGastosNaArea(SacaRacao** relatorioRacoes);

        /**
         * @brief Coloca um animal na area (a area passa a ser dona do ponteiro).
         * @param a animal a adicionar
         * @param silencioso true para nao imprimir mensagens
         * @throw std::runtime_error se o animal for nulo ou o ID ja existir na area
         */
        void adicionarAnimal(Animal* a, bool silencioso = false);
        /** @brief Escreve a linha da area no arquivo de areas da fazenda. */
        void escreverNoArquivo(std::ofstream& out, std::string idDono, std::string nomeFazenda);
        /**
         * @brief Tira o animal da area, apaga-o do arquivo da categoria e libera a memoria.
         * @param idAnimal ID do animal
         */
        virtual void removerAnimal(string idAnimal);
        /**
         * @brief Tira o animal da area SEM apagar (usado em transferencias e na quarentena).
         * @param idAnimal ID do animal
         * @return o animal (quem chama vira dono) ou nullptr se nao estiver na area
         */
        virtual Animal* extrairAnimal(string idAnimal);
        /**
         * @brief Tira varios animais do arquivo da categoria numa leitura so (usado na promocao e na venda em lote).
         * @param tipo "vaca", "touro", "boicorte" ou "bezerro"
         * @param ids vetor com os IDs
         * @param qtd quantidade de IDs
         */
        static void removerAnimaisDoArquivo(const std::string& tipo, const std::string* ids, int qtd);
        /**
         * @brief Promove os bezerros com 12 meses ou mais para o destino recomendado (vaca, touro ou boi de corte).
         * @param confirmar true para perguntar Y/N a cada bezerro
         * @param silencioso true para nao imprimir nada (o Motor do Tempo promove sozinho e resume no relatorio)
         * @return quantos foram promovidos
         */
        int promoverAnimal(bool confirmar = true, bool silencioso = false);
        /** @return o animal com esse ID nesta area, ou nullptr */
        Animal* buscarAnimal(string id);
        /**
         * @brief Gasto diario de um animal desta area (racao com fator de superlotacao).
         * @param id ID do animal
         * @param precoLeite preco do leite
         * @param relatorioRacoes as 3 sacas de racao cadastradas
         * @return gasto em reais por dia
         * @throw std::runtime_error se o animal nao estiver na area
         */
        double getGastoIndividual(string id, double precoLeite, SacaRacao** relatorioRacoes);
        /**
         * @brief Gasto diario da area inteira (quem come racao paga o fator de superlotacao).
         * @param precoLeite preco do leite
         * @param relatorioRacoes as 3 sacas de racao cadastradas
         * @return gasto em reais por dia
         */
        virtual double getGastoDaArea(double precoLeite, SacaRacao** relatorioRacoes);
        /** @return custo diario da area alem do rebanho (0 aqui; a quarentena soma o custo hospitalar) */
        virtual double getCustoExtraDiario();
        /**
         * @brief Soma o dia desta area no resumo da fazenda em UMA passada pelo rebanho (o Motor do Tempo chama todo dia).
         *
         * Aplica as mesmas regras de getGastoDaArea(), getSacosGastosNaArea() e das receitas da Farm.
         * @param resumo resumo do dia que recebe a soma
         * @param precoLeite preco do leite
         * @param arrobaBoi arroba do boi (boi de corte e bezerro macho)
         * @param arrobaVaca arroba da vaca (bezerra)
         * @param relatorioRacoes as 3 sacas de racao cadastradas
         */
        void acumularResumoDiario(ResumoDiario& resumo, double precoLeite, double arrobaBoi, double arrobaVaca,
                                  SacaRacao** relatorioRacoes);
        /** @brief Imprime os animais da area. */
        void listarAnimais() const;

        /** @name Getters */
        ///@{
        string getNomeArea();                     ///< nome da area
        string getEstadoPasto();                  ///< estado do pasto
        double getArea();                         ///< tamanho em hectares
        int getCapacidadeMaxima();                ///< capacidade maxima de animais
        int getQtdAnimais();                      ///< quantidade de animais na area
        Animal** getRebanho();                    ///< vetor de animais (getQtdAnimais() posicoes)
        ContagemRebanho getContagemPorTipo() const; ///< animais por categoria
        double getPontosDesgastePasto() const;    ///< pontos de desgaste acumulados
        ///@}

        /** @name Setters */
        ///@{
        void setNomeArea(string n);               ///< define o nome
        /**
         * @brief Muda o estado do pasto (recalcula a capacidade; se o estado mudou, o desgaste volta a 0).
         * @param estado novo estado do pasto
         */
        void setEstadoPasto(string estado);
        void setArea(double a);                   ///< define o tamanho em hectares (maior que zero)
        void setPontosDesgastePasto(double pontos); ///< define os pontos de desgaste (negativos viram 0)
        ///@}
};

#endif
