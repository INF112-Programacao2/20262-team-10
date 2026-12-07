#ifndef BEZERRO_H
#define BEZERRO_H
#include "animal.hpp"

/**
 * @file bezerro.hpp
 * @brief Bezerro: aleitamento, desmame e crescimento ate a promocao.
 */

/**
 * @brief Bezerro, com aleitamento, desmame e crescimento.
 *
 * Mama ate o desmame (a partir de 7 meses) e depois come racao de recria. Aos 12 meses e promovido a
 * vaca, touro ou boi de corte (ver recomendarDestinoMaturidade()).
 */
class Bezerro : public Animal{
protected:
    double consumoLeiteLitros;
    double ganhoPesoMedioDiario;
    int idadeDesmameMeses;
    bool desmamado;
    Bezerro();
public:
    /**
     * @brief Cria um bezerro recem-nascido (mama 4 L/dia e ganha 0,7 kg/dia).
     * @param id identificador unico
     * @param s sexo ('M' ou 'F')
     * @param p peso ao nascer em kg
     */
    Bezerro(std::string id, char s, double p);
    /**
     * @brief Cria um bezerro adquirido.
     * @param id identificador unico
     * @param s sexo ('M' ou 'F')
     * @param p peso em kg
     * @param iM idade em meses
     * @param qtdF quantidade de filhos
     * @param qtdV quantidade de vacinas
     * @param filhosIniciais vetor com os IDs dos filhos ou nullptr
     * @param cLL consumo de leite em litros por dia
     * @param gPMD ganho de peso medio diario em kg
     * @param iDM idade em que foi desmamado (meses)
     * @param d true se ja foi desmamado
     */
    Bezerro(std::string id, char s, double p, int iM, int qtdF, int qtdV, std::string* filhosIniciais, double cLL, double gPMD, int iDM, bool d);
    ~Bezerro();

    /** @name Getters */
    ///@{
    double getConsumoLeiteLitros()const;   ///< litros de leite por dia (0 depois do desmame)
    double getGanhoPesoMedioDiario()const; ///< ganho de peso diario em kg
    int getIdadeDesmameMeses()const;       ///< idade do desmame em meses (0 se ainda mama)
    bool getDesmamado()const;              ///< true se ja foi desmamado
    ///@}
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;

    /** @name Setters (lancam std::invalid_argument para valores negativos) */
    ///@{
    void setConsumoLeiteLitros(double c);  ///< define o consumo de leite
    void setGanhoPesoMedioDiario(double g);///< define o ganho de peso diario
    void setIdadeDesmameMeses(int i);      ///< define a idade do desmame
    void setDesmamado(bool d);             ///< marca ou desmarca o desmame
    ///@}

    /** @brief Mamando: leite consumido x preco do leite + R$ 1,50 fixo; desmamado: racao de recria. */
    double calcularGastoDiario(double precoLeite, SacaRacao** relatorioRacao) override;
    /** @brief Valorizacao diaria pelo ganho de peso, com agio por idade e sexo (0 em quarentena ou no teto de 400 kg). */
    double calcularReceitaDiaria(double precoLeite) override;
    /** @brief Peso / 30 x arroba, com agio por idade e sexo, x fator genetico. */
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    /**
     * @brief Realiza o desmame quando a idade permite (7 meses ou mais).
     * @return true se desmamou agora; false se ja estava desmamado ou ainda e novo
     */
    bool realizarDesmame();
    /** @brief Registra a pesagem e usa o ganho medio medido como ganho diario do bezerro. */
    void registrarPesagem(double novoPeso, int novaIdadeMeses) override;
    /** @brief Ganha o proprio ganho diario ate o teto de 400 kg. */
    void avancarUmDia(bool completouMes) override;
    /** @return true a partir dos 12 meses */
    bool atingiuIdadeAdulta() const;
    /**
     * @brief Recomenda o destino na promocao.
     * @return "vaca" para femea; "touro" para macho com score genetico >= 60; senao "boicorte"
     */
    std::string recomendarDestinoMaturidade();
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    /** @brief Le o proximo bezerro do arquivo. @return o bezerro (quem chama vira dono) ou nullptr no fim */
    static Bezerro* carregarProximo(std::ifstream& arquivo);
    /** @brief Procura um bezerro pelo ID em ./data/bezerros.txt. @return o bezerro ou nullptr */
    static Bezerro* carregarBezerro(std::string id);
};

#endif
