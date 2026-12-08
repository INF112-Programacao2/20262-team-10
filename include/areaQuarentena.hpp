#ifndef AREA_QUARENTENA_HPP
#define AREA_QUARENTENA_HPP

#include "area.hpp"
#include "animal.hpp"
#include "sacaRacao.hpp"

#include <string>

// area de isolamento sanitario com uma ficha por animal
class AreaQuarentena : public Area {
    private:

        // ficha de um animal isolado na quarentena
        struct FichaIsolamento{

            std::string idAnimal_;
            std::string motivo_;
            std::string areaOrigem_;         // nome da area de onde o animal veio
            int diasRestantes_;
            double receitaPerdidaDiaria_;     // receita que o animal deixou de gerar
        };

        FichaIsolamento* fichas_;
        int qtdFichas_;
        int nivelBioseguranca_;
        std::string crmvResponsavel_;
        double custoDiarioIsolamento_;

        int buscarFicha(const std::string& idAnimal) const;
        void adicionarFicha(const FichaIsolamento& ficha);
        void removerFicha(int indice);

    public:

        AreaQuarentena(std::string nome, double hectares, int nivelBioseguranca, std::string crmvResponsavel);
        AreaQuarentena(const AreaQuarentena&) = delete;
        AreaQuarentena& operator=(const AreaQuarentena&) = delete;
        ~AreaQuarentena();

        double custoDiario(double precoLeite, SacaRacao** relatorioRacoes);

        // move o animal para a quarentena e abre a ficha
        void entradaEmQuarentena(Animal* a, Area* origem, std::string motivo, int dias, double receitaDiariaPerdida);
        void avancarDia();
        bool prontoAlta(std::string idAnimal) const;

        // devolve o animal a area de origem apos o prazo
        Animal* darAlta(std::string idAnimal);

        void removerAnimal(std::string idAnimal) override;

        Animal* extrairAnimal(std::string idAnimal) override;
        // custos e prejuizos do isolamento
        double estimativaPrejuizoIsolamento();
        double calculaPrecoHospitalarDiarioTotal();
        double calculaPrecoHospitalarDiarioAnimal(std::string id);
        void listarPacientesNestaQuarentena() const;
        double calcularFatorSuperlotacao() const override;

        std::string getAreaOrigem(std::string idAnimal) const;
        int getNivelBioseguranca() const;
        std::string getCrmvResponsavel() const;
        int getQtdPacientes() const;
        int getDiasRestantes(std::string idAnimal) const;
        double getGastoDaArea(double precoLeite, SacaRacao** relatorioRacoes) override;
        double getCustoExtraDiario() override;

        void setCustoDiarioIsolamento(double custo);
        double getCustoDiarioIsolamento() const;

        bool possuiFicha(std::string idAnimal) const;
        // restaura a ficha ao carregar a fazenda
        bool restaurarFicha(std::string idAnimal, std::string motivo, std::string areaOrigem, int dias, double receitaPerdida);
        // persistencia das fichas
        void escreverFichas(std::ostream& out) const;
        bool lerFicha(std::istream& in);

};

#endif
