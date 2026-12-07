#ifndef VACA_HPP
#define VACA_HPP
#include "animal.hpp"
#include "touro.hpp"

/**
 * @file vaca.hpp
 * @brief Vaca leiteira: producao de leite, lactacao, prenhez e ciclo reprodutivo.
 */

class Touro;

/**
 * @brief Vaca leiteira, com producao de leite, lactacao e prenhez.
 *
 * No Motor do Tempo a vaca segue o ciclo: cobertura -> gestacao de 285 dias -> parto (abre uma
 * lactacao) -> secagem aos 305 dias de lactacao ou 60 dias antes do proximo parto -> nova cobertura
 * 60 dias apos o parto.
 */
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
    /**
     * @brief Cria uma vaca adquirida (seca e vazia).
     * @param id identificador unico
     * @param p peso em kg
     * @param iM idade em meses
     * @param qtdF quantidade de filhos
     * @param qtdV quantidade de vacinas
     * @param filhosIniciais vetor com os IDs dos filhos ou nullptr
     */
    Vaca(std::string id, double p, int iM, int qtdF, int qtdV, std::string* filhosIniciais = nullptr);
    ~Vaca();

    /** @name Getters */
    ///@{
    double getProducaoLeiteDia()const;          ///< litros por dia (0 se seca)
    double getUltimaProducaoLeiteDia()const;    ///< ultima producao conhecida (guardada na secagem)
    bool getEmLactacao()const;                  ///< true se esta em lactacao
    bool getPrenha()const;                      ///< true se esta prenha
    int getDiasGestacao()const;                 ///< dias desde a cobertura (0 se vazia)
    int getDiasLactacao()const;                 ///< dias da lactacao atual (0 se seca)
    int getDiasDesdeParto()const;               ///< dias desde o ultimo parto (-1 se nunca pariu)
    ///@}
    std::string getTipoRacao() const override;
    double calcularSacosDiarios(SacaRacao** relatorioRacao) const override;
    /** @return true se ja completou a gestacao (285 dias): o Motor do Tempo registra o nascimento */
    bool prontaParaParir()const;
    /** @return true se esta vazia, com 15 meses ou mais, fora da quarentena e da espera pos-parto */
    bool aptaParaCobertura()const;
    /** @brief Usa a producao de leite / 20 L como indicador produtivo do score. */
    bool obterRazaoProducao(double& razao) const override;
    /**
     * @brief Um dia da vaca: a jovem (< 24 meses) cresce ate 550 kg; conta gestacao, lactacao e dias desde
     * o parto; seca aos 305 dias de lactacao ou 60 dias antes do parto.
     * @param completouMes true no dia em que se completam 30 dias
     */
    void avancarUmDia(bool completouMes) override;

    /**
     * @brief Define a producao diaria de leite (valores > 0 viram tambem a ultima producao conhecida).
     * @param p litros por dia
     * @throw std::invalid_argument se for negativa
     */
    void setProducaoLeiteDia(double p);
    /**
     * @brief Liga ou desliga a lactacao. Ao ligar comeca uma lactacao nova (se a producao for 0, usa a
     * ultima conhecida ou 15 L); ao desligar guarda a ultima producao e zera a atual.
     * @param l true para lactacao, false para secagem
     */
    void setEmLactacao(bool l);

    double calcularGastoDiario(double precoLeite,  SacaRacao** relatorioRacao) override;
    /** @brief Receita de leite: litros x preco do leite (0 se seca, em quarentena ou em carencia). */
    double calcularReceitaDiaria(double valorMercado) override;
    /** @brief Valor da carne + bonus de 90 dias de leite, +10% se prenha, vezes o fator genetico. */
    double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) override;
    std::string getTipo() const override;
    bool podeSerPromovido() const override;
    void imprimirFichaParcial()const override;
    /**
     * @brief Valida parentesco, idade e quarentena e registra a cobertura.
     * @param macho touro da cobertura
     * @return true se a vaca ficou prenha
     * @throw std::invalid_argument se o touro for nulo
     * @throw std::runtime_error se ja estiver prenha, tiver menos de 15 meses, algum dos dois estiver em
     * quarentena ou houver parentesco proximo
     */
    bool emprenhar(Touro* macho);
    /** @return ID do touro da prenhez atual ("" se vazia) */
    std::string getIdTouroPai() const;
    /**
     * @brief Registra o parto: a vaca fica vazia e comeca uma lactacao nova.
     * @return ID do touro pai do bezerro
     * @throw std::runtime_error se a vaca nao estiver prenha
     */
    std::string parir();
    void salvarEmArquivo() override;
    void escreverLinhaArquivo(std::ofstream& out) const override;
    /**
     * @brief Le a proxima vaca do arquivo (aceita linhas antigas, sem os contadores do ciclo).
     * @param arquivo arquivo aberto em ./data/vacas.txt
     * @return a vaca lida (quem chama vira dono) ou nullptr no fim do arquivo
     */
    static Vaca* carregarProximo(std::ifstream& arquivo);
    /**
     * @brief Procura uma vaca pelo ID em ./data/vacas.txt.
     * @param id ID procurado
     * @return a vaca (quem chama vira dono) ou nullptr se nao existir
     */
    static Vaca* carregarVaca(std::string id);
};

#endif
