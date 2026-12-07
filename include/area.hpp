#ifndef AREA_HPP
#define AREA_HPP

#include <iostream>
#include <string>
#include "animal.hpp"
#include "sacaRacao.hpp"

using std::string;

// Contagem de animais por categoria em uma area
struct ContagemRebanho {
    int vacas = 0;
    int touros = 0;
    int boisCorte = 0;
    int bezerros = 0;

    int total() const {
        return vacas + touros + boisCorte + bezerros;
    }
};

// Resumo financeiro e de consumo de UM dia, somado area por area em uma unica passada pelo rebanho
struct ResumoDiario {
    double receitaCaixa = 0.0; // leite das vacas: entra no saldo de caixa
    double valorizacao = 0.0;  // ganho de peso de boi de corte e bezerro: fica fora do caixa
    double gasto = 0.0;        // racao (com fator de superlotacao), leite dos bezerros e custos extras da area
    ConsumoRacao sacos;        // sacas por tipo de racao (com fator de superlotacao)
};

// Representa um pasto/area da fazenda e o rebanho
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
        Area(string nome, string estadoPasto, double area);
        Area(const Area&) = delete;
        Area& operator=(const Area&) = delete;
        virtual ~Area();

        double calcularLotacaoArea() const;
        // Fator de penalidade por superlotacao 
        virtual double calcularFatorSuperlotacao() const;
        // motor do tempo: roda uma vez por dia simulado. Devolve true se o pasto mudou de estado hoje
        bool atualizarDesgastePastoDia();
        double getSacoGastoIndividual(string id, SacaRacao** relatorioRacoes);
        ConsumoRacao getSacosGastosNaArea(SacaRacao** relatorioRacoes);

        // manejo de animais
        void adicionarAnimal(Animal* a, bool silencioso = false);
        void escreverNoArquivo(std::ofstream& out, std::string idDono, std::string nomeFazenda);
        virtual void removerAnimal(string idAnimal);
        Animal* extrairAnimal(string idAnimal);
        // tira varios animais do arquivo do tipo numa leitura so (usado na promocao e na venda em lote)
        static void removerAnimaisDoArquivo(const std::string& tipo, const std::string* ids, int qtd);
        // Promove bezerros aptos e retorna quantos foram promovidos
        // silencioso: nao imprime nada (o motor do tempo promove sozinho e resume no relatorio)
        int promoverAnimal(bool confirmar = true, bool silencioso = false);
        Animal* buscarAnimal(string id);
        double getGastoIndividual(string id, double precoLeite, SacaRacao** relatorioRacoes);
        virtual double getGastoDaArea(double precoLeite, SacaRacao** relatorioRacoes);
        // custo diario da area alem do rebanho (a quarentena soma o custo hospitalar)
        virtual double getCustoExtraDiario();
        // soma o dia desta area no resumo da fazenda em UMA passada pelo rebanho (o motor do tempo chama todo dia)
        void acumularResumoDiario(ResumoDiario& resumo, double precoLeite, double arrobaBoi, double arrobaVaca,
                                  SacaRacao** relatorioRacoes);
        void listarAnimais() const;

        // getters
        string getNomeArea();
        string getEstadoPasto();
        double getArea();
        int getCapacidadeMaxima();
        int getQtdAnimais();
        Animal** getRebanho();
        ContagemRebanho getContagemPorTipo() const;
        double getPontosDesgastePasto() const;

        // setters
        void setNomeArea(string n);
        void setEstadoPasto(string estado);
        void setArea(double a);
        void setPontosDesgastePasto(double pontos);
};

#endif