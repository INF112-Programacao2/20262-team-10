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
    std::replace(estadoPasto.begin(), estadoPasto.end(), '_', ' '); // substitui '_' por espaço
    Area* novaArea = new Area(nome, estadoPasto, hectares);
    try{
        fazenda.adicionarArea(novaArea, true);
    } catch (...) {
        delete novaArea;
        throw;
    }
    resumo.areas++;
}
void ParserPlanilha::lerAncestral() {
    SnapshotAncestral snap;
    lerSnapshot(snap, "ancestral");
    esperarFimDaLinha();
    fazenda.registrarOuAtualizarAncestral(snap);
    resumo.ancestrais++;
}
void ParserPlanilha::lerAnimal() {
    std::string nomeArea, tipo, idToken;
    ler(nomeArea, "area");
    ler(tipo, "tipo");
    ler(idToken, "id");
    if (fazenda.buscarArea(nomeArea) == nullptr) {
        erro("a area '" + nomeArea + "' nao existe (declare uma linha AREA antes)");
    }
    if (idComSublinhado(idToken)) {
        erro("o id '" + idToken + "' nao pode conter '_' (use letras e numeros, ex: VC001)");
    }
    SnapshotAncestral snapPai, snapMae; // nao registrado se a linha nao trouxer ancestrais
    Animal* novo = criarAnimal(tipo, idToken); // se lançar erro, nn alocou nd
    try {
        lerGenealogia(*novo, snapPai, snapMae);
        esperarFimDaLinha();
        fazenda.adicionarAnimalNaArea(nomeArea, novo, true); // a area passa a ser a dona do animal
    } catch (...) {
        delete novo;
        throw;
    }
    resumo.animais++;
    // so depois de o animal entrar na fazenda: uma linha com erro nao deixa ancestrais soltos na tabela
    if (snapPai.get_Registrado()) {
        fazenda.registrarOuAtualizarAncestral(snapPai);
        resumo.ancestrais++;
    }
    if (snapMae.get_Registrado()) {
        fazenda.registrarOuAtualizarAncestral(snapMae);
        resumo.ancestrais++;
    }
}
// ---------- genealogia ----------

void ParserPlanilha::lerGenealogia(Animal& animal, SnapshotAncestral& snapPai, SnapshotAncestral& snapMae) {
    if (!haMaisCampos()) {
        return; // linha sem genealogia
    }

    std::string idPai, idMae;
    ler(idPai, "idPai");
    ler(idMae, "idMae");

    if (idComSublinhado(idPai) || idComSublinhado(idMae)) {
        erro("idPai/idMae nao podem conter '_' (use '_' sozinho para 'desconhecido')");
    }
    const std::string idProprio = animal.getId();
    if (idPai == idProprio || idMae == idProprio) {
        erro("o animal '" + idProprio + "' nao pode ser pai ou mae de si mesmo");
    }

    if (idPai != "_") {
        animal.setIdPai(idPai);
    }
    if (idMae != "_") {
        animal.setIdMae(idMae);
    }

    // ancestrais anexados (opcionais): a posicao manda, o primeiro e o do pai e o segundo e o da mae
    if (haMaisCampos()) {
        lerSnapshot(snapPai, "ancestral do pai");
        conferirAncestralAnexado(snapPai, idPai, "pai");
    }
    if (haMaisCampos()) {
        lerSnapshot(snapMae, "ancestral da mae");
        conferirAncestralAnexado(snapMae, idMae, "mae");
    }
}

// le o registro plano de 8 campos direto para a referencia recebida e valida o conteudo
void ParserPlanilha::lerSnapshot(SnapshotAncestral& destino, const char* campo) {
    if (!destino.ler(entrada)) {
        erroCampo(campo);
    }

    const std::string id = destino.get_id();
    if (id.empty()) {
        erro(std::string("o ") + campo + " precisa ter um id");
    }
    // espaco no id decodificado = havia '_' no texto original
    if (id.find(' ') != std::string::npos || destino.getIdPai().find(' ') != std::string::npos
        || destino.getIdMae().find(' ') != std::string::npos) {
        erro("ids de ancestrais nao podem conter '_' (em '" + id + "' ou nos pais dele)");
    }

    const char sexo = destino.get_Sexo();
    if (sexo != 'M' && sexo != 'F' && sexo != ' ') {
        erro("o sexo do ancestral '" + id + "' deve ser M, F ou _");
    }
    if (destino.get_UltimoPeso() < 0.0) {
        erro("o peso do ancestral '" + id + "' nao pode ser negativo");
    }
    if (destino.getUltimaIdadeMeses() < 0) {
        erro("a idade do ancestral '" + id + "' nao pode ser negativa");
    }
    if (destino.get_ScoreBase() < 0.0 || destino.get_ScoreBase() > SCORE_MAXIMO) {
        erro("o score do ancestral '" + id + "' deve estar entre 0 e 100");
    }
    if (destino.getIdPai() == id || destino.getIdMae() == id) {
        erro("o ancestral '" + id + "' nao pode ser pai ou mae de si mesmo");
    }
}

// o registro anexado precisa ser do pai/mae citado nas colunas anteriores (senao ha coluna deslocada)
void ParserPlanilha::conferirAncestralAnexado(const SnapshotAncestral& snap, const std::string& idEsperado,
                                              const char* campo) const {
    if (idEsperado == "_") {
        erro(std::string("ha um ancestral anexado, mas o id do ") + campo + " e '_'");
    }
    if (snap.get_id() != idEsperado) {
        erro("o ancestral anexado '" + snap.get_id() + "' nao e o " + campo + " '" + idEsperado + "'");
    }
}

// sobrou campo no fim da linha? normalmente e arquivo no formato antigo ou coluna fora do lugar
void ParserPlanilha::esperarFimDaLinha() {
    std::string sobra;
    if (entrada >> sobra) {
        erro("campo inesperado '" + sobra + "' no fim da linha (formato desatualizado ou coluna a mais?)");
    }
}

// espia o proximo caractere sem consumir: ha mais algum campo nesta linha?
bool ParserPlanilha::haMaisCampos() {
    entrada >> std::ws;
    return entrada.peek() != std::char_traits<char>::eof();
}

// ---------- fabricas de animais ----------

Animal* ParserPlanilha::criarAnimal(const std::string& tipo, const std::string& idToken) {
    if (tipo == "vaca") return criarVaca(idToken);
    if (tipo == "touro") return criarTouro(idToken);
    if (tipo == "boicorte") return criarBoicorte(idToken);
    if (tipo == "bezerro") return criarBezerro(idToken);
    erro("tipo de animal desconhecido '" + tipo + "' (use vaca, touro, boicorte ou bezerro)");
}

// em todas: primeiro le e valida os campos, so depois resolve o id (AUTO consome o proximo id)
Animal* ParserPlanilha::criarVaca(const std::string& idToken) {
    double peso = 0.0, litros = 0.0;
    int idade = 0, lactando = 0;
    lerPesoEIdade(peso, idade);
    ler(lactando, "lactacao");
    ler(litros, "litros de leite");
    if (litros < 0.0) {
        erro("os litros de leite nao podem ser negativos");
    }

    Vaca* vaca = new Vaca(resolverId("vaca", idToken), peso, idade, 0, 0);
    try {
        vaca->setEmLactacao(lactando != 0);
        if (lactando != 0) {
            vaca->setProducaoLeiteDia(litros);
        }
    } catch (...) {
        delete vaca;
        throw;
    }
    return vaca;
}

Animal* ParserPlanilha::criarTouro(const std::string& idToken) {
    double peso = 0.0, valorDose = 0.0;
    int idade = 0;
    lerPesoEIdade(peso, idade);
    ler(valorDose, "valor da dose");

    return new Touro(resolverId("touro", idToken), peso, idade, 0, 0, nullptr, valorDose);
}

Animal* ParserPlanilha::criarBoicorte(const std::string& idToken) {
    double peso = 0.0, rendimento = 0.0;
    int idade = 0, engorda = 0;
    lerPesoEidade(peso, idade);
    ler(engorda, "fase de engorda");
    ler(rendimento, "rendimento de carcaca");

    Boicorte* boi = new Boicorte(resolverId("boicorte", idToken), peso, idade, 0, 0);
    try {
        boi->setFaseEngorda(engorda != 0);
        boi->setrendimentoCarcaca(rendimento);
    } catch (...) {
        delete boi;
        throw;
    }
    return boi;
}

Animal* ParserPlanilha::criarBezerro(const std::string& idToken) {
    char sexo = ' ';
    double peso = 0.0;
    int idade = 0, desmamado = 0;
    ler(sexo, "sexo");
    lerPesoEidade(peso, idade);
    ler(desmamado, "desmamado");
    sexo = static_cast<char>(std::toupper(static_cast<unsigned char>(sexo)));
    if (sexo != 'M' && sexo != 'F') {
        erro("o sexo do bezerro deve ser M ou F");
    }
    // mesma regra de Bezerro::realizarDesmame: so desmama a partir dos 7 meses
    bool jaDesmamou = (desmamado != 0);
    if (jaDesmamou && idade < IDADE_DESMAME_MINIMA) {
        erro("um bezerro com menos de 7 meses nao pode estar desmamado");
    }
    double consumoLeite = jaDesmamou ? 0.0 : CONSUMO_LEITE_PADRAO;
    int idadeDesmame = jaDesmamou ? idade : 0;

    return new Bezerro(resolverId("bezerro", idToken), sexo, peso, idade, 0, 0, nullptr,
                       consumoLeite, GANHO_PESO_PADRAO, idadeDesmame, jaDesmamou);
}
//  leitura de campos 

void ParserPlanilha::ler(std::string& destino, const char* campo) {
    if (!(entrada >> destino)) erroCampo(campo);
}
void ParserPlanilha::ler(double& destino, const char* campo) {
    if (!(entrada >> destino)) erroCampo(campo);
}
void ParserPlanilha::ler(int& destino, const char* campo) {
    if (!(entrada >> destino)) erroCampo(campo);
}
void ParserPlanilha::ler(char& destino, const char* campo) {
    if (!(entrada >> destino)) erroCampo(campo);
}
void ParserPlanilha::lerPesoEidade(double& peso, int& idade) {
    ler(peso, "peso");
    ler(idade, "idade");
    if (peso <= 0.0) {
        erro("o peso deve ser maior que zero");
    }
    if (idade < 0) {
        erro("a idade nao pode ser negativa");
    }
}
std::string ParserPlanilha::resolverId(const std::string& tipo, const std::string& idToken) {
    return (idToken == "AUTO") ? fazenda.gerarProximoId(tipo) : idToken;
}

void ParserPlanilha::erro(const std::string& motivo) const {
    throw std::runtime_error(motivo);
}
void ParserPlanilha::erroCampo(const char* campo) const {
    erro(std::string("valor ausente ou invalido no campo '") + campo + "'");
}
