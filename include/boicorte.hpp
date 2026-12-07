#ifndef BOICORTE_HPP
#define BOICORTE_HPP
#include "animal.hpp"

// Boi de corte, com rendimento de carcaca e meta de abate
class Boicorte : public Animal{
private:
    double rendimentoCarcaca;
    double metaAbatePeso;
    bool faseEngorda;
    Boicorte();
public:
    //construtor para animal adquirido
    Boicorte(std::string id, double p, int iM, int qtdF, int qtdV);
    //construtor para bezerro promovido
    ~Boicorte();
    //gets
    double getrendimentoCarcaca()const;
    double getmetaAbatePeso()const;
    bool getFaseEngorda()const;
    //sets
    void setrendimentoCarcaca(double r);
    void setmetaAbatePeso(double m);
    void setFaseEngorda(bool f);
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;
    //metodos herança
    double calcularGastoDiario(double precoLeite,  SacaRacao** relatorioRacao) override;
    double calcularReceitaDiaria(double valorMercado) override;
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    // Indica se o animal atingiu peso e rendimento para o abate.
    bool prontoAbate() const;
    void avancarUmDia(bool completouMes) override;
    bool obterRazaoProducao(double& razao) const override;
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    static Boicorte* carregarProximo(std::ifstream& arquivo);
    static Boicorte* carregarBoicorte(std::string id);
};

#endif