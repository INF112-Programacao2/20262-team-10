#ifndef BEZERRO_H
#define BEZERRO_H
#include "animal.hpp"

// bezerro: aleitamento, desmame e promocao
class Bezerro : public Animal{
protected:
    double consumoLeiteLitros;
    double ganhoPesoMedioDiario;
    int idadeDesmameMeses;
    bool desmamado;
    Bezerro();
public:
    Bezerro(std::string id, char s, double p);
    Bezerro(std::string id, char s, double p, int iM, int qtdF, int qtdV, std::string* filhosIniciais, double cLL, double gPMD, int iDM, bool d);
    ~Bezerro();

    double getConsumoLeiteLitros()const;
    double getGanhoPesoMedioDiario()const;
    int getIdadeDesmameMeses()const;
    bool getDesmamado()const;
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;

    void setConsumoLeiteLitros(double c);
    void setGanhoPesoMedioDiario(double g);
    void setIdadeDesmameMeses(int i);
    void setDesmamado(bool d);

    double calcularGastoDiario(double precoLeite, SacaRacao** relatorioRacao) override;
    // receita pela valorizacao do ganho de peso
    double calcularReceitaDiaria(double precoLeite) override;
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    // desmame a partir de 7 meses
    bool realizarDesmame();
    void registrarPesagem(double novoPeso, int novaIdadeMeses) override;
    void avancarUmDia(bool completouMes) override;
    bool atingiuIdadeAdulta() const;
    // destino sugerido aos 12 meses
    std::string recomendarDestinoMaturidade();
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    static Bezerro* carregarProximo(std::ifstream& arquivo);
    static Bezerro* carregarBezerro(std::string id);
};

#endif
