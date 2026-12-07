#ifndef USER_HPP
#define USER_HPP

#include <iostream>
#include "sacaRacao.hpp"

/**
 * @file user.hpp
 * @brief Usuario do sistema: credenciais, cotacoes de mercado e precos de racao.
 */

/**
 * @brief Usuario do sistema, com credenciais e cotacoes de mercado.
 *
 * Guarda o preco do leite, as arrobas (boi e vaca), o dolar e as 3 sacas de racao. O dolar salvo e a
 * REFERENCIA dos precos de racao: so muda junto com eles (atualizarCotacoes()), nunca so pela simulacao.
 * Tudo e gravado em ./data/usuarios.txt (a senha so como hash).
 */
class User {
    private:
        std::string idUsuario;
        std::string login; //usuario
        std::string senhaHash;
        std::string nomeProprietario;
        std::string perfilAcesso;
        User();

        SacaRacao** TiposRacoes;
        double cotacaoDolar;
        double precoLeite;
        double precoArrobaBoi;
        double precoArrobaVaca;

    public:
        /**
         * @brief Cria um usuario novo com cotacoes e precos de racao padrao.
         * @param login nome de login
         * @param senha senha em texto (so o hash e guardado)
         * @param nome nome do proprietario
         * @param perfil perfil de acesso (ex.: "administrador")
         */
        User(std::string login, std::string senha, std::string nome, std::string perfil);
        User(const User&) = delete;
        User& operator=(const User&) = delete;
        ~User();
        /**
         * @brief Gera o hash da senha (std::hash).
         * @param senha senha em texto
         * @return hash em texto
         */
        static std::string gerarHash(const std::string& senha);
        /**
         * @brief Confere login e senha em ./data/usuarios.txt.
         * @return true se o login existe e a senha confere
         */
        static bool autenticar(std::string login, std::string senha);
        /**
         * @brief So CONSULTA o dolar na API (curl com limite de 5 s), sem alterar o usuario.
         * @param cotacao recebe a cotacao se a consulta der certo
         * @return false se nao conseguiu (sem internet, tempo esgotado, resposta invalida)
         */
        bool consultarCotacaoDolar(double& cotacao);
        /** @brief Consulta o dolar e, se der certo, grava no usuario (senao mantem o valor anterior). */
        void atualizarCotacaoDolar();
        /** @brief Consulta a arroba do boi e da vaca na API e grava no usuario. */
        void atualizarCotacaoArroba();
        /** @brief Atualiza arroba e dolar pela API e pede ao usuario leite e precos/pesos das sacas; depois salva. */
        void atualizarCotacoes();
        /** @brief Grava (ou atualiza) o usuario em ./data/usuarios.txt. */
        void salvarEmArquivo();
        /** @return proximo ID numerico livre em ./data/usuarios.txt */
        std::string gerarProximoId();
        /**
         * @brief Carrega um usuario conferindo a senha.
         * @return o usuario (quem chama vira dono) ou nullptr se nao existir ou a senha nao conferir
         */
        static User* carregarUsuario(std::string login, std::string senha);

        /** @name Getters */
        ///@{
        std::string getNomeProprietario() const;  ///< nome do proprietario
        double getPrecoLeite();                   ///< preco do litro de leite
        double getCotacaoDolar();                 ///< dolar de referencia dos precos de racao
        double getCotacaoArrobaBoi();             ///< arroba do boi
        double getCotacaoArrobaVaca();            ///< arroba da vaca
        double getSacaRacaoEngorda();             ///< preco da saca de engorda
        double getSacaRacaoAvulsa();              ///< preco da saca avulsa
        double getSacaRacaoRecria();              ///< preco da saca de recria
        double getKgRacaoEngorda();               ///< peso (kg) da saca de engorda
        double getKgRacaoAvulsa();                ///< peso (kg) da saca avulsa
        double getKgRacaoRecria();                ///< peso (kg) da saca de recria
        SacaRacao** getRelatorioRacao();          ///< as 3 sacas (engorda, avulsa, recria)
        std::string getId();                      ///< ID do usuario
        ///@}

        /** @name Setters */
        ///@{
        void setPrecoLeite(double p);             ///< define o preco do leite
        void setCotacaoDolar(double p);           ///< define o dolar de referencia
        void setPrecoArrobaBoi(double p);         ///< define a arroba do boi
        void setPrecoArrobaVaca(double p);        ///< define a arroba da vaca
        void setPrecoSacaRacaoEngorda(double p);  ///< define o preco da saca de engorda
        void setPrecoSacaRacaoAvulsa(double p);   ///< define o preco da saca avulsa
        void setPrecoSacaRacaoRecria(double p);   ///< define o preco da saca de recria
        void setKgRacaoEngorda(double p);         ///< define o peso da saca de engorda
        void setKgRacaoAvulsa(double p);          ///< define o peso da saca avulsa
        void setKgRacaoRecria(double p);          ///< define o peso da saca de recria
        ///@}
};

#endif
