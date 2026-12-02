#ifndef PARSERPLANILHA_HPP
#define PARSERPLANILHA_HPP

#include <iosfwd>
#include <sstream>
#include <string>

//class declaration for evitar dependência circular(chamar varias vzs a mesma class)

class Farm;
class Animal;
class SnapshotAncestral;

struct ResumoImportacao {
    int areas = 0;
    int animais = 0;
    int ancestrais = 0; // registros lidos (linhas ANCESTRAL + os anexados no fim de linhas ANIMAL)
};

class ParserPlanilha {
    private:
        Farm& fazenda; // referencia para nn sobrecarregar o parser com posse da fazenda
        std::istringstream entrada; //linha atual reaproveitada a cada linha, nao cria stream por linha
        int numLinha;
        ResumoImportacao resumo;
        explicit ParserPlanilha(Farm& f); //so metodos estaticos criam um parser
        //leitura
        void lerFluxo(std::istream& fonte);
        void processarLinha(std::string& texto);
        void lerArea();
        void lerAncestral();
        void lerAnimal();
        void esperarFimDaLinha();
        bool hamaiscampos();
        //genealogia que trem doidimais da conta gente sô
        // acestrais anexados tem q voltar por referencia ( nn pode trazer nada se nn houver nd a ser "trazido"? )
        void lerGenealogia(Animal& animal, SnapshotAncestral& snapPai, SnapshotAncestral& snapMae);
        void lerSnapshot(SnapshotAncestral& destino, const char* campo);
        void conferirAncestralAnexado(const SnapshotAncestral& snap, const std::string& idEsperado, const char* campo) const;
        // volta de animal, porque? porque retorna o animal do new
        Animal* criarAnimal(const std::string& tipo,const std::string& idToken);
        Animal* criarVaca(const std::string& idToken);
        Animal* criarTouro(const std::string& idToken);
        Animal* criarBoicorte(const std::string& idToken);
        Animal* criarBezerro(const std::string& idToken);
        //leitura volta na referencia
        void ler(std::string& destino, const char* campo);
        void ler(double& destino, const char* campo);
        void ler(int& destino, const char* campo);
        void ler(char& destino, const char* campo);
        void lerPesoEidade(double& peso, int& idade);
        std::string resolverId(const std::string& tipo,const std::string& idToken);
        [[noreturn]] void erro(const std::string& motivo) const;
        [[noreturn]] void erroCampo(const char* campo) const;
    public:
        static ResumoImportacao importar(const  std::string& caminho, Farm& fazenda);
        static ResumoImportacao importar(std::istream& fonte, Farm& fazenda);
        static ResumoImportacao converterCsv(std::istream& csv, std::ostream& txt);
        //Le o CSV inteiro e so grava o .txt se nao houver erro(nunca deixa pela metade)
        static ResumoImportacao converterCsv(const std::string& caminhoCsv, const std::string& caminhoTxt);
        //converte na memoria (sem criar arquivo) e importa pra fazenda
        static ResumoImportacao importarCsv(const std::string& caminhoCsv, Farm& fazenda);
};


#endif 