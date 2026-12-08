#ifndef AREA_HPP
#define AREA_HPP

#include <iostream>
#include <string>
#include "animal.hpp"
#include "sacaRacao.hpp"

using std::string;

// contagem de animais por categoria em uma area
struct ContagemRebanho {
    int vacas = 0;
    int touros = 0;
    int boisCorte = 0;
    int bezerros = 0;

    int total() const {
        return vacas + touros + boisCorte + bezerros;
    }
};

// totais financeiros de um dia somados area por area
struct ResumoDiario {
    double receitaCaixa = 0.0;
    double valorizacao = 0.0;
    double gasto = 0.0;
    ConsumoRacao sacos;
};

// pasto com rebanho, lotacao e desgaste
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

        // lotacao e superlotacao
        double calcularLotacaoArea() const;
        virtual double calcularFatorSuperlotacao() const;
        // desgaste do pasto no motor do tempo
        bool atualizarDesgastePastoDia();
        double getSacoGastoIndividual(string id, SacaRacao** relatorioRacoes);
        ConsumoRacao getSacosGastosNaArea(SacaRacao** relatorioRacoes);

        // posse e movimentacao do rebanho
        void adicionarAnimal(Animal* a, bool silencioso = false);
        void escreverNoArquivo(std::ofstream& out, std::string idDono, std::string nomeFazenda);
        virtual void removerAnimal(string idAnimal);
        virtual Animal* extrairAnimal(string idAnimal);
        static void removerAnimaisDoArquivo(const std::string& tipo, const std::string* ids, int qtd);
        // promove bezerros com 12 meses ou mais
        int promoverAnimal(bool confirmar = true, bool silencioso = false);
        Animal* buscarAnimal(string id);
        double getGastoIndividual(string id, double precoLeite, SacaRacao** relatorioRacoes);
        virtual double getGastoDaArea(double precoLeite, SacaRacao** relatorioRacoes);
        virtual double getCustoExtraDiario();
        // soma receita, valorizacao e gasto do dia
        void acumularResumoDiario(ResumoDiario& resumo, double precoLeite, double arrobaBoi, double arrobaVaca,
                                  SacaRacao** relatorioRacoes);
        void listarAnimais() const;

        string getNomeArea();
        string getEstadoPasto();
        double getArea();
        int getCapacidadeMaxima();
        int getQtdAnimais();
        Animal** getRebanho();
        ContagemRebanho getContagemPorTipo() const;
        double getPontosDesgastePasto() const;

        void setNomeArea(string n);
        void setEstadoPasto(string estado);
        void setArea(double a);
        void setPontosDesgastePasto(double pontos);
};

#endif
