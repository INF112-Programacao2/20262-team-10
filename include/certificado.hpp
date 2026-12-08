#ifndef CERTIFICADO_HPP
#define CERTIFICADO_HPP

#include <string>
#include "animal.hpp"

class Farm;

// gera certificado e arvore genealogica em texto
class GerenciadorCertificado {
    private:
        static std::string nomeDeArquivoSeguro(const std::string& id);
        static std::string rotuloSexo(char sexo);
        static std::string formatarNumero(double valor, int casas);
        static std::string dadosDaCategoria(const Animal* animal);
        static void escreverNoDaArvore(std::string& saida, const Farm& fazenda, const std::string& id,
                                       const std::string& lado, int nivel);

    public:

        // monta a arvore a partir dos ancestrais
        static std::string formatarArvoreGenealogica(const Farm& fazenda, const Animal* animal);

        static std::string gerarTexto(const Farm& fazenda, Animal* animal);

        // grava o certificado no disco
        static std::string emitirCertificado(const Farm& fazenda, Animal* animal, const std::string& pasta);

        static std::string emitirCertificado(const Farm& fazenda, Animal* animal);
};

#endif
