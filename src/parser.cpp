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
ResumoImportacao ParserPlanilha::importar(const std::string& caminho, Farm& fazenda) {
    std::ifstream arquivo(caminho);
    if (!arquivo.is_open()){
        throw std::runtime_error("Nao foi possivel abrir o arquivo: " + caminho);
    }
    return importar(arquivo, fazenda); //ifstream é istream
}

ResumoImportacao ParserPlanilha::importar(std::istream& fonte, Farm& fazenda) {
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
    if (!hamaiscampos()) {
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
    // ancestrais anexados (opcionais): a posicao manda, o primeiro do pai e o segundo da mae
    if (hamaiscampos()) {
        lerSnapshot(snapPai, "ancestral do pai");
        conferirAncestralAnexado(snapPai, idPai, "pai");
    }
    if (hamaiscampos()) {
        lerSnapshot(snapMae, "ancestral da mae");
        conferirAncestralAnexado(snapMae, idMae, "mae");
    }
}
// le o registro direto para a referencia recebida e valida o conteudo
void ParserPlanilha::lerSnapshot(SnapshotAncestral& destino, const char* campo) {
    if (!destino.ler(entrada)) {
        erroCampo(campo);
    }

    const std::string id = destino.get_id();
    if (id.empty()) {
        erro(std::string("o ") + campo + " precisa ter um id");
    }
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

// espia o proximo caractere
bool ParserPlanilha::hamaiscampos() {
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

// em todas: primeiro le e valida os campos, so depois resolve o id (consome o proximo id)
Animal* ParserPlanilha::criarVaca(const std::string& idToken) {
    double peso = 0.0, litros = 0.0;
    int idade = 0, lactando = 0;
    lerPesoEidade(peso, idade);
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
    lerPesoEidade(peso, idade);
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

// conversao de CSV para TXT (para importar) - nao cria arquivo se houver erro
namespace {
    const char BOM_UTF8[] = "\xEF\xBB\xBF"; // o Excel grava isso no comeco do CSV "UTF-8"
    [[noreturn]] void erroCsv(int numLinha, const std::string& motivo) {
        throw std::runtime_error("Linha " + std::to_string(numLinha) + " (CSV): " + motivo);
    }
    std::string maiuscula(std::string texto) {
        for (char& c : texto) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        return texto;
    }
    std::string minuscula(std::string texto) {
        for (char& c : texto) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return texto;
    }
    // espaco sempre sobra nas bordas; TAB so e "espaco" quando nao e o separador
    bool ehEspaco(char c, char sep) {
        return c == ' ' || (c == '\t' && sep != '\t');
    }
    // o separador e o que mais aparece na primeira linha de dados (empate -> virgula)
    char detectarSeparador(const std::string& linha) {
        const int virgulas = static_cast<int>(std::count(linha.begin(), linha.end(), ','));
        const int pontoEVirgulas = static_cast<int>(std::count(linha.begin(), linha.end(), ';'));
        const int tabs = static_cast<int>(std::count(linha.begin(), linha.end(), '\t'));
        if (pontoEVirgulas > virgulas && pontoEVirgulas >= tabs) {
            return ';';
        }
        if (tabs > virgulas && tabs > pontoEVirgulas) {
            return '\t';
        }
        return ',';
    }
    // Le a celula que comeca em 'pos' e deixa 'pos' depois do separador.
    // Devolve true se veio um separador, isto e, ainda existe uma celula depois desta.
    bool proximaCelula(const std::string& linha, std::string::size_type& pos, char sep,
                       std::string& celula, int numLinha) {
        celula.clear();
        const std::string::size_type n = linha.size();
        while (pos < n && ehEspaco(linha[pos], sep)) {
            pos++;
        }
        if (pos < n && linha[pos] == '"') {
            pos++; // abriu aspas: ate fechar, o separador e texto comum e "" vira "
            bool fechou = false;
            while (pos < n && !fechou) {
                if (linha[pos] != '"') {
                    celula += linha[pos++];
                } else if (pos + 1 < n && linha[pos + 1] == '"') {
                    celula += '"';
                    pos += 2;
                } else {
                    fechou = true;
                    pos++;
                }
            }
            if (!fechou) {
                erroCsv(numLinha, "aspas abertas e nao fechadas (celula com quebra de linha nao e suportada)");
            }
            while (pos < n && ehEspaco(linha[pos], sep)) {
                pos++;
            }
            if (pos < n && linha[pos] != sep) {
                erroCsv(numLinha, "texto depois das aspas de fechamento da celula");
            }
        } else {
            while (pos < n && linha[pos] != sep) {
                celula += linha[pos++];
            }
            while (!celula.empty() && ehEspaco(celula.back(), sep)) {
                celula.pop_back();
            }
        }
        if (pos < n) {
            pos++; // consome o separador
            return true;
        }
        return false;
    }
    // "80,5" -> verdadeiro (so vale quando a virgula nao e o separador)
    bool pareceNumeroComVirgula(const std::string& texto) {
        int virgulas = 0, digitos = 0;
        for (std::string::size_type i = 0; i < texto.size(); ++i) {
            const char c = texto[i];
            if (c == ',') {
                virgulas++;
            } else if (std::isdigit(static_cast<unsigned char>(c))) {
                digitos++;
            } else if (!((c == '-' || c == '+') && i == 0)) {
                return false;
            }
        }
        return virgulas == 1 && digitos >= 1;
    }
    // o .txt separa campos por espaco, entao a celula nao pode ter espaco: "Pasto Sul" -> "Pasto_Sul"
    void normalizarCelula(std::string& celula, char sep) {
        if (sep != ',' && pareceNumeroComVirgula(celula)) {
            std::replace(celula.begin(), celula.end(), ',', '.');
        }
        std::replace(celula.begin(), celula.end(), ' ', '_');
        std::replace(celula.begin(), celula.end(), '\t', '_');
    }
    // quantas celulas tem uma linha ANIMAL ate antes do idPai (conta o proprio comando); 0 = tipo desconhecido
    int celulasFixasAnimal(const std::string& tipo) {
        if (tipo == "touro") {
            return 7; // ANIMAL area tipo id peso idade dose
        }
        if (tipo == "vaca" || tipo == "boicorte" || tipo == "bezerro") {
            return 8; // campos especificos do tipo
        }
        return 0;
    }
    // Celula vazia no fim da linha some (o Excel completa as linhas com virgulas), mas um registro de ancestral tem sempre 8 campos: se a linha parou depois do score, completa idPai/idMae com '_'.
    int quantosUnderscoresFaltam(const std::string& comando, int fixas, int ultimo) {
        int inicioBloco = 0;
        if (comando == "ANCESTRAL") {
            inicioBloco = 1; // ANCESTRAL id sexo peso idade status score idPai idMae
            if (ultimo - inicioBloco >= 8) {
                return 0;
            }
        } else if (comando == "ANIMAL") {
            if (ultimo == fixas) {
                return 1; // so o idPai foi informado: a mae fica '_'
            }
            inicioBloco = fixas + 2; // depois de idPai e idMae vem o snapshot do pai e o da mae (8 + 8)
            if (ultimo > fixas + 17) {
                return 0;
            }
        } else {
            return 0;
        }
        if (ultimo < inicioBloco) {
            return 0;
        }
        const int posicao = (ultimo - inicioBloco) % 8; // 5 = score, 6 = idPai, 7 = idMae
        return (posicao >= 5 && posicao < 7) ? 7 - posicao : 0;
    }
    // Converte UMA linha de dados do CSV. 'comando' sai vazio quando a linha for o cabecalho.
    std::string converterLinha(const std::string& linha, char sep, int numLinha,
                               bool primeiraDeDados, std::string& comando) {
        std::string saida, celula;
        std::string::size_type pos = 0;
        int indice = 0, ultimo = 0, vazias = 0, fixas = 0;
        bool haMais = true;
        comando.clear();
        while (haMais) {
            haMais = proximaCelula(linha, pos, sep, celula, numLinha);
            normalizarCelula(celula, sep);
            if (indice == 0) {
                if (primeiraDeDados && minuscula(celula) == "comando") {
                    return "# " + linha; // cabecalho vira comentario e mantem a numeracao das linhas
                }
                comando = maiuscula(celula);
                if (comando != "AREA" && comando != "ANCESTRAL" && comando != "ANIMAL") {
                    erroCsv(numLinha, "comando desconhecido '" + celula + "' na primeira coluna (use AREA, ANCESTRAL ou ANIMAL)");
                }
                saida = comando;
            } else {
                if (indice == 2 && comando == "ANIMAL") {
                    celula = minuscula(celula);
                    fixas = celulasFixasAnimal(celula);
                    if (fixas == 0) {
                        erroCsv(numLinha, "tipo de animal desconhecido '" + celula + "' (use vaca, touro, boicorte ou bezerro)");
                    }
                }
                if (celula.empty()) {
                    vazias++; // so vira '_' se aparecer algo preenchido depois
                } else {
                    for (; vazias > 0; --vazias) {
                        saida += " _";
                    }
                    saida += ' ';
                    saida += celula;
                    ultimo = indice;
                }
            }
            indice++;
        }
        if (comando == "ANIMAL" && fixas == 0) {
            erroCsv(numLinha, "faltam colunas: ANIMAL precisa de area, tipo e id");
        }
        for (int i = quantosUnderscoresFaltam(comando, fixas, ultimo); i > 0; --i) {
            saida += " _";
        }
        return saida;
    }
}
ResumoImportacao ParserPlanilha::converterCsv(std::istream& csv, std::ostream& txt) {
    ResumoImportacao resumo;
    std::string linha, comando;
    int numLinha = 0;
    char sep = ',';
    bool separadorDetectado = false;
    bool primeiraDeDados = true;
    while (std::getline(csv, linha)) {
        numLinha++;
        if (numLinha == 1 && linha.compare(0, 3, BOM_UTF8) == 0) {
            linha.erase(0, 3);
        }
        if (!linha.empty() && linha.back() == '\r') {
            linha.pop_back();
        }
        if (!linha.empty() && linha[0] == '#') {
            txt << linha << '\n'; // comentario passa direto
            continue;
        }
        if (linha.find_first_not_of(" \t,;") == std::string::npos) {
            txt << '\n'; // linha em branco (ou so de separadores, como o Excel exporta)
            continue;
        }
        if (!separadorDetectado) {
            sep = detectarSeparador(linha);
            separadorDetectado = true;
        }
        txt << converterLinha(linha, sep, numLinha, primeiraDeDados, comando) << '\n';
        primeiraDeDados = false;

        if (comando == "AREA") {
            resumo.areas++;
        } else if (comando == "ANCESTRAL") {
            resumo.ancestrais++;
        } else if (comando == "ANIMAL") {
            resumo.animais++;
        }
    }
    return resumo;
}
ResumoImportacao ParserPlanilha::converterCsv(const std::string& caminhoCsv, const std::string& caminhoTxt) {
    if (caminhoCsv == caminhoTxt) {
        throw std::runtime_error("O arquivo de saida nao pode ser o proprio CSV: " + caminhoCsv);
    }
    std::ifstream arquivoCsv(caminhoCsv);
    if (!arquivoCsv.is_open()) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo CSV: " + caminhoCsv);
    }
    std::ostringstream convertido; // so grava em disco se o CSV inteiro estiver correto
    ResumoImportacao resumo = converterCsv(arquivoCsv, convertido);

    std::ofstream arquivoTxt(caminhoTxt);
    if (!arquivoTxt.is_open()) {
        throw std::runtime_error("Nao foi possivel criar o arquivo: " + caminhoTxt);
    }
    arquivoTxt << convertido.str();
    arquivoTxt.flush();
    if (!arquivoTxt) {
        throw std::runtime_error("Falha ao gravar o arquivo: " + caminhoTxt);
    }
    return resumo;
}
ResumoImportacao ParserPlanilha::importarCsv(const std::string& caminhoCsv, Farm& fazenda) {
    std::ifstream arquivoCsv(caminhoCsv);
    if (!arquivoCsv.is_open()) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo CSV: " + caminhoCsv);
    }
    std::ostringstream convertido;
    converterCsv(arquivoCsv, convertido);
    std::istringstream fonte(convertido.str());
    return importar(fonte, fazenda);
}