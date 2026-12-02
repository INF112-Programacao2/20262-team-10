#include "parserplanilha.hpp"
#include "farm.hpp"
#include "area.hpp"
#include "animal.hpp"
#include "vaca.hpp"
#include "touro.hpp"
#include "boicorte.hpp"
#include "bezerro.hpp"
#include "snapshotancestral.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>

namespace {
    const double CONSUMO_LEITE_PADRAO = 4.0;
    const double GANHO_PESO_PADRAO = 0.7;
    const int IDADE_DESMAME_MINIMA = 7;
    const double SCORE_MAXIMO = 100.0;

    bool idComSublinhado(const std::string& id) {
        return id != "_" && id.find('_') != std::string::npos;
    }
}
ParserPlanilha::ParserPlanilha(Farm& f) : fazenda(f), numLinha(0) {}
//Entrada Publica
ResumoIportacao ParserPlanilha::importar(const std::string& caminho, Farm& fazenda) {
    std::ifstream arquivo(caminho);
    if (!arquivo.is_open()){
        throw std::runtime_error("Nao foi possivel abrir o arquivo: " + caminho);
    }
    return importar(arquivo, fazenda); //ifstream é istream
}

ResumoIportacao ParserPlanilha::importar(std::istream& fonte, Farm& fazenda) {
    ParserPlanilha parser(fazenda);
    parser.lerFluxo(fonte);
    return parser.resumo;
}

// leitura linha a linha
void ParserPlanilha::lerFluxo(std::istream& fonte){
    std::string texto;
    while (std::getline(fonte, texto)){
        numLinha++;
        try {
            processarLinha(texto);
        } catch (const std::exception& e){
            // erro sai com numero da linha para saber onde corrigir
            throw std::runtime_error("Linha " + std::to_string(numLinha) + ": " + e.what());
        }
    }
}

void ParserPlanilha::processarLinha(std::string& texto){
    if(!texto.empty() && texto.back() == '\r'){
        texto.pop_back();
    }
    if (texto.empty() || texto[0] == '#'){
        return; // ignora linhas vazias ou comentários
    }
    entrada.clear();
    entrada.str(texto);
    std::string comando;
    if(!(entrada >> comando)){
        return;
    }
    if (comando == "AREA"){
        lerArea();
    } else if (comando == "ANCESTRAL"){
        lerAncestral();
    } else if (comando == "ANIMAL"){
        lerAnimal();
    } else {
        erro("comando desconhecido '" + comando + "' (use AREA, ANCESTRAL ou ANIMAL)");
    }
}

void ParserPlanilha::lerArea(){
    std::string nome, estadoPasto;
    double hectares = 0.0;
    ler(nome, "nome da area");
    ler(estadoPasto, "estado do pasto");
    ler(hectares, "hectares");
    esperarFimDaLinha();
}