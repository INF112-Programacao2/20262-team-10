#ifndef VACA_HPP
#define VACA_HPP
#include "animal.hpp"
#include "touro.hpp"

class Touro;

// vaca: leite e ciclo reprodutivo
class Vaca : public Animal{
private:
    double producaoLeiteDia;
    double ultimaProducaoLeiteDia;
    bool emLactacao, prenha;
    std::string idTouroPai;
    // ciclo reprodutivo (motor do tempo)
    int diasGestacao;   // dias desde a cobertura (0 se vazia)
    int diasLactacao;   // dias desde o inicio da lactacao atual (0 se seca)
    int diasDesdeParto; // dias desde o ultimo parto (-1 = sem parto registrado)
    Vaca();
    // campos da vaca depois da base, na ordem do arquivo (os 3 contadores ficam no fim: arquivo antigo nao os tem)
    void escreverCampos(std::ostream& out) const;
    void lerContadoresOpcionais(std::istream& resto);
public:
    Vaca(std::string id, double p, int iM, int qtdF, int qtdV, std::string* filhosIniciais = nullptr);
    ~Vaca();

    double getProducaoLeiteDia()const;
    double getUltimaProducaoLeiteDia()const;
    bool getEmLactacao()const;
    bool getPrenha()const;
    int getDiasGestacao()const;
    int getDiasLactacao()const;
    int getDiasDesdeParto()const;
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;
    // controle do ciclo reprodutivo
    bool prontaParaParir()const;
    bool aptaParaCobertura()const;
    bool obterRazaoProducao(double& razao) const override;
    void avancarUmDia(bool completouMes) override;

    void setProducaoLeiteDia(double p);
    void setEmLactacao(bool l);

    double calcularGastoDiario(double precoLeite,  SacaRacao** relatorioRacao) override;
    double calcularReceitaDiaria(double valorMercado) override;
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    // cobertura e parto
    bool emprenhar(Touro* macho);
    std::string getIdTouroPai() const;
    std::string parir();
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    static Vaca* carregarProximo(std::ifstream& arquivo);
    static Vaca* carregarVaca(std::string id);
};

#endif
