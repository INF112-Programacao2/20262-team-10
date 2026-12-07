#ifndef BOICORTE_HPP
#define BOICORTE_HPP
#include "animal.hpp"

/**
 * @file boicorte.hpp
 * @brief Boi de corte.
 */

/**
 * @brief Boi de corte, com rendimento de carcaca, fase de engorda e meta de abate.
 *
 * Ganha 0,7 kg/dia (1,4 na engorda) ate o teto de 700 kg. No Motor do Tempo e vendido sozinho quando
 * atinge a meta de abate.
 */
class Boicorte : public Animal{
private:
    double rendimentoCarcaca;
    double metaAbatePeso;
    bool faseEngorda;
    Boicorte();
public:
    /**
     * @brief Cria um boi de corte adquirido (rendimento 50%, fora da engorda, sem meta propria).
     * @param id identificador unico
     * @param p peso em kg
     * @param iM idade em meses
     * @param qtdF quantidade de filhos
     * @param qtdV quantidade de vacinas
     */
    Boicorte(std::string id, double p, int iM, int qtdF, int qtdV);
    ~Boicorte();

    /** @name Getters */
    ///@{
    double getrendimentoCarcaca()const;  ///< rendimento de carcaca (0 a 1)
    double getmetaAbatePeso()const;      ///< meta de abate em kg (0 = usa o padrao de 600 kg)
    bool getFaseEngorda()const;          ///< true se esta na engorda
    ///@}

    /** @name Setters */
    ///@{
    void setrendimentoCarcaca(double r); ///< define o rendimento (aceita 0,52 ou 52 = 52%)
    void setmetaAbatePeso(double m);     ///< define a meta de abate em kg (0 = padrao)
    void setFaseEngorda(bool f);         ///< liga ou desliga a engorda
    ///@}
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;

    double calcularGastoDiario(double precoLeite,  SacaRacao** relatorioRacao) override;
    /** @brief Valorizacao diaria pelo ganho de peso (0 em quarentena ou no teto de 700 kg). */
    double calcularReceitaDiaria(double valorMercado) override;
    /** @brief Arrobas de carcaca (peso x rendimento / 15) x arroba, +5% na engorda, x fator genetico. */
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    /** @return true se o peso atingiu a meta de abate (ou 600 kg, se nao houver meta) */
    bool prontoAbate() const;
    /** @brief Ganha 0,7 kg/dia (1,4 na engorda) ate 700 kg. */
    void avancarUmDia(bool completouMes) override;
    /** @brief Usa o rendimento de carcaca / 52% como indicador produtivo do score. */
    bool obterRazaoProducao(double& razao) const override;
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    /** @brief Le o proximo boi do arquivo. @return o boi (quem chama vira dono) ou nullptr no fim */
    static Boicorte* carregarProximo(std::ifstream& arquivo);
    /** @brief Procura um boi pelo ID em ./data/boicortes.txt. @return o boi ou nullptr */
    static Boicorte* carregarBoicorte(std::string id);
};

#endif
