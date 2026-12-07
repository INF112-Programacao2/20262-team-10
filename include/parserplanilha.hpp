#ifndef PARSERPLANILHA_HPP
#define PARSERPLANILHA_HPP

#include <iosfwd>
#include <string>

/**
 * @file parserplanilha.hpp
 * @brief Importacao em lote de areas, ancestrais e animais (.txt ou planilha .csv).
 */

//classe para evitar dependência circular
class Farm;
class Animal;

/**
 * @brief Totais lidos por uma importacao em lote.
 */
struct ResumoImportacao {
    int areas = 0;      ///< areas criadas
    int animais = 0;    ///< animais importados
    int ancestrais = 0; ///< registros lidos (linhas ANCESTRAL + os anexados no fim de linhas ANIMAL)
};

/**
 * @brief Importa lotes (.txt ou CSV) para a fazenda. So metodos estaticos: nao guarda estado entre importacoes.
 *
 * O formato do lote tem uma linha por registro: AREA, ANCESTRAL ou ANIMAL. O CSV do Excel (separador , ; ou
 * TAB) e convertido para esse formato na memoria, sem gravar arquivo nenhum.
 */
class ParserPlanilha {
    public:
        ParserPlanilha() = delete;
        /**
         * @brief Le o lote no formato .txt (AREA / ANCESTRAL / ANIMAL), venha de arquivo ou da memoria.
         *
         * Reaproveita areas que ja existem e recalcula os scores geneticos no fim.
         * @param fonte fluxo com as linhas do lote
         * @param fazenda fazenda que recebe os dados
         * @return totais importados
         * @throw std::runtime_error na primeira linha com erro (informa o numero da linha)
         */
        static ResumoImportacao importarLote(std::istream& fonte, Farm& fazenda);
        /**
         * @brief Abre o arquivo; se for CSV converte na memoria (sem gravar .txt no disco) e importa.
         * @param caminho caminho do .txt ou .csv
         * @param fazenda fazenda que recebe os dados
         * @return totais importados
         * @throw std::runtime_error se nao conseguir abrir o arquivo ou houver erro de formato
         */
        static ResumoImportacao importarArquivo(const std::string& caminho, Farm& fazenda);
        /**
         * @brief Monta o animal com os campos do tipo.
         * @param tipo "vaca", "touro", "boicorte" ou "bezerro"
         * @param id ID do animal
         * @param campos fluxo posicionado nos campos especificos do tipo
         * @param numLinha numero da linha (para a mensagem de erro)
         * @return o animal criado com new (quem chama vira dono)
         * @throw std::runtime_error se faltar campo ou o tipo for desconhecido
         */
        static Animal* construirAnimal(const std::string& tipo, const std::string& id, std::istream& campos, int numLinha);
        /**
         * @brief Converte o CSV (separador , ; ou TAB) para o texto do lote.
         * @param csv fluxo com o CSV
         * @param txt fluxo que recebe o texto convertido
         * @return totais lidos
         * @throw std::runtime_error na primeira linha com erro
         */
        static ResumoImportacao converterCsv(std::istream& csv, std::ostream& txt);
        /** @return true se a extensao for .csv (sem diferenciar maiusculas) */
        static bool ehArquivoCsv(const std::string& caminho);
};


#endif
