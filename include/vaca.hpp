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
    Vaca();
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