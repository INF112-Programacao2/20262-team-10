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
        // Promove bezerros aptos e retorna quantos foram promovidos
        int promoverAnimal(bool confirmar = true);
        Animal* buscarAnimal(string id);
        double getGastoIndividual(string id, double precoLeite, SacaRacao** relatorioRacoes);
        virtual double getGastoDaArea(double precoLeite, SacaRacao** relatorioRacoes);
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