#ifndef PARSERPLANILHA_HPP
#define PARSERPLANILHA_HPP

#include <iosfwd>
#include <string>

//classe para evitar dependência circular
class Farm;
class Animal;

// Totais lidos por uma importacao em lote
struct ResumoImportacao {
    int areas = 0;
    int animais = 0;
    int ancestrais = 0; // registros lidos (linhas ANCESTRAL + os anexados no fim de linhas ANIMAL)
};

// Importa lotes (.txt ou CSV) para a fazenda. So metodos estaticos: nao guarda estado entre importacoes
class ParserPlanilha {
    public:
        ParserPlanilha() = delete;
        // le o lote no formato .txt (AREA / ANCESTRAL / ANIMAL), venha de arquivo ou da memoria
        static ResumoImportacao importarLote(std::istream& fonte, Farm& fazenda);
        // abre o arquivo; se for CSV converte na memoria (sem gravar .txt no disco) e importa
        static ResumoImportacao importarArquivo(const std::string& caminho, Farm& fazenda);
        // monta o animal com os campos do tipo (volta o animal do new; quem chama vira dono)
        static Animal* construirAnimal(const std::string& tipo, const std::string& id, std::istream& campos, int numLinha);
        // converte o CSV (separador , ; ou TAB) para o texto do lote; lanca excecao na 1a linha com erro
        static ResumoImportacao converterCsv(std::istream& csv, std::ostream& txt);
        // extensao .csv sem diferenciar maiusculas
        static bool ehArquivoCsv(const std::string& caminho);
};


#endif
