#ifndef AREA_QUARENTENA_HPP
#define AREA_QUARENTENA_HPP

#include "area.hpp"
#include "animal.hpp"
#include "sacaRacao.hpp"

#include <string>

/**
 * @file areaQuarentena.hpp
 * @brief Area de isolamento sanitario.
 */

/**
 * @brief Area de isolamento sanitario de animais.
 *
 * Cada animal isolado tem uma ficha (motivo, area de origem, dias restantes e receita que deixou de gerar).
 * O custo hospitalar diario depende do nivel de biosseguranca. A quarentena nao sofre superlotacao.
 */
class AreaQuarentena : public Area {
    private:

        // Ficha de um animal isolado na quarentena
        struct FichaIsolamento{

            std::string idAnimal_;
            std::string motivo_;
            std::string areaOrigem_;         //nome da area de onde o animal veio
            int diasRestantes_;
            double receitaPerdidaDiaria_;     //receita que o animal deixou de gerar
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

        /**
         * @brief Cria a area de quarentena (o estado do pasto e sempre "intermediario").
         * @param nome nome da area
         * @param hectares tamanho em hectares
         * @param nivelBioseguranca nivel de biosseguranca, de 1 a 3 (aumenta o custo hospitalar)
         * @param crmvResponsavel CRMV do veterinario responsavel (obrigatorio)
         * @throw std::invalid_argument se o nivel ou o CRMV forem invalidos
         */
        AreaQuarentena(std::string nome, double hectares, int nivelBioseguranca, std::string crmvResponsavel);
        AreaQuarentena(const AreaQuarentena&) = delete;
        AreaQuarentena& operator=(const AreaQuarentena&) = delete;
        ~AreaQuarentena();

        /**
         * @brief Custo economico diario: gasto real da area (racao + isolamento) mais a receita que os animais
         * deixaram de gerar.
         * @param precoLeite preco do leite
         * @param relatorioRacoes as 3 sacas de racao cadastradas
         * @return custo em reais por dia
         */
        double custoDiario(double precoLeite, SacaRacao** relatorioRacoes);

        /**
         * @brief Move o animal da area de origem para a quarentena e abre a ficha.
         * @param a animal (precisa estar na area de origem)
         * @param origem area de onde o animal sai
         * @param motivo motivo do isolamento
         * @param dias dias de isolamento (maior que zero)
         * @param receitaDiariaPerdida receita diaria que o animal deixa de gerar
         * @throw std::invalid_argument para dados invalidos
         * @throw std::runtime_error se o animal ja estiver em quarentena ou nao estiver na origem
         */
        void entradaEmQuarentena(Animal* a, Area* origem, std::string motivo, int dias, double receitaDiariaPerdida);
        /** @brief Passa um dia nas fichas (a carencia avanca em Animal::avancarUmDia, chamado pela Farm). */
        void avancarDia();
        /** @return true se o animal tem ficha e ja cumpriu os dias de isolamento */
        bool prontoAlta(std::string idAnimal) const;

        /**
         * @brief Da alta: tira o animal da quarentena (marca como fora de quarentena) e fecha a ficha.
         *
         * A Farm deve ler getAreaOrigem() ANTES, porque a ficha some depois da alta.
         * @param idAnimal ID do animal
         * @return o animal (quem chama vira dono e o devolve a area de origem)
         * @throw std::runtime_error se nao estiver em quarentena ou ainda nao cumpriu o periodo
         */
        Animal* darAlta(std::string idAnimal);

        /** @brief Fecha a ficha (se houver) e remove o animal como em Area::removerAnimal(). */
        void removerAnimal(std::string idAnimal) override;

        /** @brief Fecha a ficha (se houver), marca como fora de quarentena e extrai o animal da area. */
        Animal* extrairAnimal(std::string idAnimal) override;
        /** @return prejuizo estimado ate a alta de todos (dias restantes x (receita perdida + isolamento)) */
        double estimativaPrejuizoIsolamento();
        /** @return custo hospitalar diario de todos os isolados */
        double calculaPrecoHospitalarDiarioTotal();
        /**
         * @brief Custo hospitalar diario de um animal isolado.
         * @param id ID do animal
         * @return custo em reais por dia
         * @throw std::runtime_error se o animal nao estiver em quarentena
         */
        double calculaPrecoHospitalarDiarioAnimal(std::string id);
        /** @brief Imprime as fichas dos animais isolados. */
        void listarPacientesNestaQuarentena() const;
        /** @return sempre 1,0: a quarentena nao sofre superlotacao */
        double calcularFatorSuperlotacao() const override;

        /** @name Getters */
        ///@{
        std::string getAreaOrigem(std::string idAnimal) const;  ///< area de onde o animal veio
        int getNivelBioseguranca() const;                       ///< nivel de biosseguranca
        std::string getCrmvResponsavel() const;                 ///< CRMV do responsavel
        int getQtdPacientes() const;                            ///< animais isolados
        int getDiasRestantes(std::string idAnimal) const;       ///< dias que faltam para a alta
        ///@}
        /** @brief Gasto em dinheiro: racao (calculada pela Area) + custo hospitalar; a receita perdida nao entra. */
        double getGastoDaArea(double precoLeite, SacaRacao** relatorioRacoes) override;
        /** @return custo hospitalar diario de isolamento */
        double getCustoExtraDiario() override;

        /** @brief Define o custo diario de isolamento por animal. */
        void setCustoDiarioIsolamento(double custo);
        /** @return custo diario de isolamento por animal */
        double getCustoDiarioIsolamento() const;

        /** @return true se o animal tem ficha nesta quarentena */
        bool possuiFicha(std::string idAnimal) const;
        /**
         * @brief Recria a ficha de um animal que ja esta na area (usado ao carregar a fazenda).
         * @return false se o ID for vazio, ja tiver ficha ou o animal nao estiver na area
         */
        bool restaurarFicha(std::string idAnimal, std::string motivo, std::string areaOrigem, int dias, double receitaPerdida);
        /** @brief Escreve as fichas no arquivo de quarentena. */
        void escreverFichas(std::ostream& out) const;
        /** @brief Le uma ficha gravada por escreverFichas(). @return false se faltar algum campo */
        bool lerFicha(std::istream& in);

};

#endif
