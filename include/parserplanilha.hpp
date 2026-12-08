#ifndef PARSERPLANILHA_HPP
#define PARSERPLANILHA_HPP

#include <iosfwd>
#include <string>

// evita dependencia circular
class Farm;
class Animal;

// totais lidos em uma importacao
struct ResumoImportacao {
    int areas = 0;
    int animais = 0;
    int ancestrais = 0;
};

// importa lotes .txt e converte planilhas .csv
class ParserPlanilha {
    public:
        ParserPlanilha() = delete;
        static ResumoImportacao importarLote(std::istream& fonte, Farm& fazenda);
        static ResumoImportacao importarArquivo(const std::string& caminho, Farm& fazenda);
        static Animal* construirAnimal(const std::string& tipo, const std::string& id, std::istream& campos, int numLinha);
        // converte csv para o formato do lote
        static ResumoImportacao converterCsv(std::istream& csv, std::ostream& txt);
        static bool ehArquivoCsv(const std::string& caminho);
};

#endif
