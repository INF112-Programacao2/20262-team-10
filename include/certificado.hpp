#ifndef CERTIFICADO_HPP
#define CERTIFICADO_HPP

#include <string>
#include "animal.hpp"

/**
 * @file certificado.hpp
 * @brief Emissao do certificado zootecnico de um animal em .txt.
 */

class Farm;

/**
 * @brief Gera o certificado zootecnico de um animal vivo em .txt simples.
 *
 * A arvore genealogica e lida da tabela de ancestrais da fazenda (Farm::buscarAncestral).
 * So tem metodos estaticos.
 */
class GerenciadorCertificado {
    private:
        static std::string nomeDeArquivoSeguro(const std::string& id);
        static std::string rotuloSexo(char sexo);
        static std::string formatarNumero(double valor, int casas);
        static std::string dadosDaCategoria(const Animal* animal);
        static void escreverNoDaArvore(std::string& saida, const Farm& fazenda, const std::string& id,
                                       const std::string& lado, int nivel);

    public:

        /**
         * @brief Monta a arvore genealogica (pai, mae e geracoes anteriores) em texto.
         * @param fazenda fazenda com a tabela de ancestrais
         * @param animal animal do certificado
         * @return texto indentado da arvore, ou aviso de que nao ha ancestrais
         * @throw std::invalid_argument se o animal for nulo
         */
        static std::string formatarArvoreGenealogica(const Farm& fazenda, const Animal* animal);

        /**
         * @brief Gera o texto completo do certificado (dados, sanidade, score e genealogia).
         * @param fazenda fazenda do animal
         * @param animal animal do certificado
         * @return texto do certificado
         * @throw std::invalid_argument se o animal for nulo
         * @throw std::runtime_error se o animal estiver em quarentena
         */
        static std::string gerarTexto(const Farm& fazenda, Animal* animal);

        /**
         * @brief Grava o certificado em pasta/certificado_<id>.txt (cria a pasta se preciso).
         * @param fazenda fazenda do animal
         * @param animal animal do certificado
         * @param pasta pasta de destino
         * @return caminho do arquivo gravado
         * @throw std::runtime_error se nao conseguir criar a pasta ou gravar o arquivo
         */
        static std::string emitirCertificado(const Farm& fazenda, Animal* animal, const std::string& pasta);

        /**
         * @brief Grava o certificado na pasta padrao ./certificados.
         * @param fazenda fazenda do animal
         * @param animal animal do certificado
         * @return caminho do arquivo gravado
         */
        static std::string emitirCertificado(const Farm& fazenda, Animal* animal);
};

#endif
