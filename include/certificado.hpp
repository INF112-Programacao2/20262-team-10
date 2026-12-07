#ifndef CERTIFICADO_HPP
#define CERTIFICADO_HPP

#include <string>
#include "animal.hpp"

class Farm;

// gera o certificado de um animal vivo em .txt simples
// arvore genealogica e lida da buscarAncestral na farm
// Gera o certificado zootecnico de um animal em .txt.
class GerenciadorCertificado {
    private:
        static std::string nomeDeArquivoSeguro(const std::string& id);
        static std::string rotuloSexo(char sexo);
        static std::string formatarNumero(double valor, int casas);
        static std::string dadosDaCategoria(const Animal* animal);
        static void escreverNoDaArvore(std::string& saida, const Farm& fazenda, const std::string& id,
                                       const std::string& lado, int nivel);

    public:
    
        static std::string formatarArvoreGenealogica(const Farm& fazenda, const Animal* animal);

        static std::string gerarTexto(const Farm& fazenda, Animal* animal);

        static std::string emitirCertificado(const Farm& fazenda, Animal* animal, const std::string& pasta);

        static std::string emitirCertificado(const Farm& fazenda, Animal* animal);
};

#endif