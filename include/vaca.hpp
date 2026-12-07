#ifndef VACA_HPP
#define VACA_HPP
#include "animal.hpp"
#include "touro.hpp"

class Touro;

// Vaca leiteira, com producao de leite, lactacao e prenhez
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
    //construtor animal adquirido
    Vaca(std::string id, double p, int iM, int qtdF, int qtdV, std::string* filhosIniciais = nullptr);
    //metodo bezerro promovido
    ~Vaca();
    //gets
    double getProducaoLeiteDia()const;
    double getUltimaProducaoLeiteDia()const;
    bool getEmLactacao()const;
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;
    bool getPrenha()const;
    int getDiasGestacao()const;
    int getDiasLactacao()const;
    int getDiasDesdeParto()const;
    // ja completou a gestacao (285 dias): o motor do tempo registra o nascimento
    bool prontaParaParir()const;
    // vazia, com idade e fora da quarentena/espera pos-parto: o motor do tempo pode cobrir
    bool aptaParaCobertura()const;
    bool obterRazaoProducao(double& razao) const override;
    void avancarUmDia(bool completouMes) override;
    //sets
    void setProducaoLeiteDia(double p);
    void setEmLactacao(bool l);
    //metodos herança
    double calcularGastoDiario(double precoLeite,  SacaRacao** relatorioRacao) override;
    double calcularReceitaDiaria(double valorMercado) override;
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    // Valida parentesco/idade e registra a cobertura
    bool emprenhar(Touro* macho);
    std::string getIdTouroPai() const;
    // Registra o parto e retorna o ID do bezerro gerado
    std::string parir();
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    static Vaca* carregarProximo(std::ifstream& arquivo);
    static Vaca* carregarVaca(std::string id);
};

#endif