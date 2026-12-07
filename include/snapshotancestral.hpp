#ifndef SNAPSHOTANCESTRAL_HPP
#define SNAPSHOTANCESTRAL_HPP

#include <string>
#include <iosfwd>

/**
 * @file snapshotancestral.hpp
 * @brief Registro leve de um animal para a tabela compartilhada de ancestrais.
 */

/**
 * @brief Copia leve dos dados de um animal para a tabela de ancestrais.
 *
 * Guarda o suficiente para o score genetico (peso, idade, score base, pai e mae) mesmo depois que o
 * animal sai do rebanho (venda ou morte).
 */
class SnapshotAncestral {
    private:
        bool registrado_;
        std::string id_;
        char sexo_;
        double ultimoPeso_;
        int ultimaIdadeMeses;
        std::string status_;
        double scoreBase_;
        std::string idPai;
        std::string idMae;

    public:
        /** @brief Cria um registro vazio (nao registrado). */
        SnapshotAncestral();

        /**
         * @brief Cria o registro de um ancestral.
         * @param id ID do animal
         * @param sexo 'M' ou 'F'
         * @param ultimoPeso ultimo peso conhecido em kg
         * @param status situacao (ex.: "ativo", "vendido", "morto")
         * @param scoreBase score base (0 a 100)
         * @param idPai ID do pai ("" se desconhecido)
         * @param idMae ID da mae ("" se desconhecida)
         * @param ultimaIdadeMeses ultima idade conhecida em meses
         */
        SnapshotAncestral(std::string id, char sexo, double ultimoPeso, std::string status,
                          double scoreBase = 0.0, std::string idPai = "", std::string idMae = "",
                          int ultimaIdadeMeses = 0);

        /** @name Getters */
        ///@{
        bool get_Registrado() const;       ///< true se o registro tem dados
        std::string get_id() const;        ///< ID do animal
        char get_Sexo() const;             ///< 'M' ou 'F'
        double get_UltimoPeso() const;     ///< ultimo peso conhecido (kg)
        int getUltimaIdadeMeses() const;   ///< ultima idade conhecida (meses)
        std::string get_Status() const;    ///< situacao do animal
        double get_ScoreBase() const;      ///< score base (0 a 100)
        std::string getIdPai() const;      ///< ID do pai
        std::string getIdMae() const;      ///< ID da mae
        ///@}

        /** @name Setters */
        ///@{
        void set_ScoreBase(double s);               ///< define o score base
        void setUltimoPeso(double p);               ///< define o ultimo peso
        void setUltimaIdadeMeses(int idade);        ///< define a ultima idade
        void setStatus(const std::string& s);       ///< define a situacao
        void setIdPai(const std::string& idPai);    ///< define o pai
        void setIdMae(const std::string& idMae);    ///< define a mae
        ///@}

        /**
         * @brief Atualiza os dados de um registro existente (pai e mae vazios nao apagam os ja conhecidos).
         * @param ultimoPeso ultimo peso conhecido em kg
         * @param status situacao do animal
         * @param scoreBase score base (0 a 100)
         * @param idPai ID do pai ("" mantem o atual)
         * @param idMae ID da mae ("" mantem a atual)
         * @param ultimaIdadeMeses ultima idade conhecida em meses
         */
        void atualizarDados(double ultimoPeso, const std::string& status, double scoreBase,
                            const std::string& idPai, const std::string& idMae, int ultimaIdadeMeses);

        /**
         * @brief Escreve o registro numa linha de texto (campos separados por espaco).
         * @param out fluxo de saida
         */
        void escrever(std::ostream& out) const;

        /**
         * @brief Le um registro no formato de escrever().
         * @param in fluxo de entrada
         * @return true se leu todos os campos
         */
        bool ler(std::istream& in);
};

#endif
