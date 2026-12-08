#ifndef TOURO_HPP
#define TOURO_HPP
#include "animal.hpp"
#include "vaca.hpp"

class Vaca;

// touro reprodutor
class Touro : public Animal{
private:
    double valorDoseSemen;
    int dosesEstoque, qtdCoberturas;
    Touro();
public:
    Touro(std::string id, double p, int iM, int qtdF, int qtdV, std::string* filhosIniciais = nullptr, double vDS = 0.0);
    Touro(Animal *bezerroPromovido);
    ~Touro();

    double getValorDoseSemen()const;
    int getDosesEstoque()const;
    int getQtdCoberturas()const;
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;
    void avancarUmDia(bool completouMes) override;

    void setValorDoseSemen(double v);
    void setDosesEstoque(int d);
    void setQtdCoberturas(int q);

    double calcularGastoDiario(double precoLeite,  SacaRacao** relatorioRacao) override;
    double calcularReceitaDiaria(double valorMercado) override;
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    double calcularValorVendaMercado(double precoArroba);
    // cobre uma vaca apta
    bool cobrirFemea(Vaca* femea);
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    static Touro* carregarProximo(std::ifstream& arquivo);
    static Touro* carregarTouro(std::string id);
};

#endif
