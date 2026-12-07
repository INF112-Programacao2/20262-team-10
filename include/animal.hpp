#ifndef ANIMAL_HPP
#define ANIMAL_HPP

#include <string>
#include "sacaRacao.hpp"
#include "snapshotancestral.hpp"
#include "historico.hpp"
#include "medicamento.hpp"

// Classe base abstrata de todos os animais da fazenda.
class Animal {
protected:
    std::string _id, estadoSaude, temperamento;
    char sexo;
    double peso;
    int idadeMeses, qtdFilhos, qtdVacinas;
    bool EmQuarentena;
    std::string idPai;
    std::string idMae;
    std::string* idFilhos;
    HistoricoSanitario* historico;

    // Score genetico e valor de mercado
    double pesoNascimento;
    double ganhoMedioPeso;
    double scoreBase;             // 0 a 100
    double ajusteDescendentes;
    double scoreGenetico;
    double valorVendaSugerido;

    Animal();
    std::string formatarTextoSalvar(std::string texto) const;
    std::string formatarTextoCarregar(std::string texto) const;
    void escreverBase(std::ofstream& out) const;
    bool carregarBase(std::ifstream& in);

    virtual bool obterRazaoProducao(double& razao) const;
     // soma kg ao peso sem ultrapassar o teto (quem ja esta acima do teto nao perde peso)
    void ganharPeso(double kg, double teto);
    void atualizarGanhoMedioPeso(); // ganho medio de vida (kg/dia) a partir do peso e da idade atuais

public:
    Animal(std::string id, char s, double p);

    Animal(const Animal&) = delete;
    Animal& operator=(const Animal&) = delete;

    // Inicializador sobrecarga ex: animal comprado
    Animal(std::string id, char s, double p, int iM, int qtdF,
           int qtdV, std::string* filhosIniciais = nullptr);

    virtual double calcularGastoDiario(double precoLeite, SacaRacao** relatorioRacao) = 0;
    virtual double calcularReceitaDiaria(double valorMercado) = 0;
    virtual double calcularValorVendaSugerido(double precoArroba, double precoLeite = 0.0) = 0;
    virtual std::string getTipoRacao() const = 0;
    virtual double calcularSacosDiarios(SacaRacao** relatorioRacao) const = 0;
    virtual void salvarEmArquivo() = 0;
    virtual void escreverLinhaArquivo(std::ofstream& out) const = 0;
    virtual ~Animal();
    HistoricoSanitario& getHistorico();
    bool aplicarMedicamento(const Medicamento& m, int dia);
    bool emCarencia() const;
    void avancarDiaSanitario();
    virtual void avancarUmDia(bool completouMes);
    void transferirHistoricoDe(Animal& outro);

    // gets
    std::string getId() const;
    std::string getEstadoSaude() const;
    std::string getTemperamento() const;
    char getSexo() const;
    double getPeso() const;
    int getIdadeMeses() const;
    int getQtdFilhos() const;
    int getQtdvacinas() const;
    bool getQuarentena() const;
    std::string getPai() const;
    std::string getMae() const;
    std::string* getFilhos() const;
    double getPesoNascimento() const;
    double getGanhoMedioPeso() const;
    double getScoreBase() const;
    double getAjusteDescendentes() const;
    double getScoreGenetico() const;
    double getValorVendaSugerido() const;

    // sets
    void setIdPai(std::string idPai);
    void setIdMae(std::string idMae);
    void setPesoNascimento(double p);
    void setAjusteDescendentes(double pontos);
    void setValorVendaSugerido(double valor);
    void adicionarFilho(const std::string& idFilho);
    void setQuarentena(bool estaEmQuarentena);

    // score genetico
    virtual void registrarPesagem(double novoPeso, int novaIdadeMeses);
    // Calcula o score base (0 a 100) a partir de peso e idade
    double calcularScoreBase();
    // Recalcula o score genetico considerando os ancestrais
    void recalcularScoreGenetico(int qtdAncestrais, double ajusteAncestrais);
    double getFatorPrecoGenetico() const;
    void copiarDadosGeneticosDe(const Animal& outro);
    void copiarEstadoParaPromocao(const Animal& outro);

    // cria um registro plano para a tabela compartilhada de ancestrais
    SnapshotAncestral criarSnapshot(const std::string& status = "ativo") const;

    // metodos usados para verificar promocao
    virtual std::string getTipo() const = 0;
    virtual bool podeSerPromovido() const = 0;

    virtual void imprimirFichaParcial() const = 0;
};

#endif