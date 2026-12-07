#ifndef TOURO_HPP
#define TOURO_HPP
#include "animal.hpp"
#include "vaca.hpp"

/**
 * @file touro.hpp
 * @brief Touro reprodutor.
 */

class Vaca;

/**
 * @brief Touro reprodutor, com estoque de doses de semen e contagem de coberturas.
 */
class Touro : public Animal{
private:
    double valorDoseSemen;
    int dosesEstoque, qtdCoberturas;
    Touro();
public:
    /**
     * @brief Cria um touro adquirido.
     * @param id identificador unico
     * @param p peso em kg
     * @param iM idade em meses
     * @param qtdF quantidade de filhos
     * @param qtdV quantidade de vacinas
     * @param filhosIniciais vetor com os IDs dos filhos ou nullptr
     * @param vDS valor de cada dose de semen em reais
     * @throw std::invalid_argument se o valor da dose for negativo
     */
    Touro(std::string id, double p, int iM, int qtdF, int qtdV, std::string* filhosIniciais = nullptr, double vDS = 0.0);
    /** @brief Construtor de bezerro promovido (declarado, mas a promocao usa o construtor acima). */
    Touro(Animal *bezerroPromovido);
    ~Touro();

    /** @name Getters */
    ///@{
    double getValorDoseSemen()const;   ///< valor de cada dose de semen
    int getDosesEstoque()const;        ///< doses em estoque
    int getQtdCoberturas()const;       ///< coberturas realizadas
    ///@}
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;
    /** @brief O touro jovem (< 24 meses) cresce ate 900 kg; o adulto mantem o peso. */
    void avancarUmDia(bool completouMes) override;

    /** @name Setters (lancam std::invalid_argument para valores negativos) */
    ///@{
    void setValorDoseSemen(double v);  ///< define o valor da dose
    void setDosesEstoque(int d);       ///< define as doses em estoque
    void setQtdCoberturas(int q);      ///< define as coberturas realizadas
    ///@}

    double calcularGastoDiario(double precoLeite,  SacaRacao** relatorioRacao) override;
    /** @brief O touro nao gera receita diaria (devolve 0). */
    double calcularReceitaDiaria(double valorMercado) override;
    /** @brief Igual a calcularValorVendaMercado(), guardando o resultado. */
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    /**
     * @brief Valor de mercado: carne (peso / 30 x arroba) com fator genetico ate 84 meses, mais 70% do
     * valor das doses em estoque.
     * @param precoArroba preco da arroba
     * @return valor em reais
     * @throw std::invalid_argument se o preco for negativo
     */
    double calcularValorVendaMercado(double precoArroba);
    /**
     * @brief Cobre a vaca (as validacoes de parentesco ficam em Vaca::emprenhar) e conta a cobertura.
     * @param femea vaca a ser coberta
     * @return true se a cobertura foi registrada
     * @throw std::invalid_argument se a vaca for nula
     * @throw std::runtime_error se o touro tiver menos de 15 meses ou a vaca recusar a cobertura
     */
    bool cobrirFemea(Vaca* femea);
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    /** @brief Le o proximo touro do arquivo. @return o touro (quem chama vira dono) ou nullptr no fim */
    static Touro* carregarProximo(std::ifstream& arquivo);
    /** @brief Procura um touro pelo ID em ./data/touros.txt. @return o touro ou nullptr */
    static Touro* carregarTouro(std::string id);
};

#endif
