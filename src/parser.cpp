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
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
    const double CONSUMO_LEITE_PADRAO = 4.0;
    const double GANHO_PESO_PADRAO = 0.7;
    const int IDADE_DESMAME_MINIMA = 7;

    std::string sublinhadoParaEspaco(std::string texto) {
        std::replace(texto.begin(), texto.end(), '_', ' ');
        return texto;
    }
}

// monta o animal conforme o tipo
Animal* ParserPlanilha::construirAnimal(const std::string& tipo, const std::string& id,
                                        std::istream& campos, int numLinha) {
    Animal* novoAnimal = nullptr;

    if (tipo == "vaca") {
        double peso, litros;
        int idade, lact;
        if (!(campos >> peso >> idade >> lact >> litros)) {
            throw std::runtime_error("Dados invalidos para vaca na linha " + std::to_string(numLinha));
        }
        Vaca* v = new Vaca(id, peso, idade, 0, 0);
        if (lact != 0) {
            v->setEmLactacao(true);
            v->setProducaoLeiteDia(litros);
        } else {
            v->setEmLactacao(false);
        }
        novoAnimal = v;
    }
    else if (tipo == "touro") {
        double peso, dose;
        int idade;
        if (!(campos >> peso >> idade >> dose)) {
            throw std::runtime_error("Dados invalidos para touro na linha " + std::to_string(numLinha));
        }
        novoAnimal = new Touro(id, peso, idade, 0, 0, nullptr, dose);
    }
    else if (tipo == "boicorte") {
        double peso, rendimento;
        int idade, eng;
        if (!(campos >> peso >> idade >> eng >> rendimento)) {
            throw std::runtime_error("Dados invalidos para boicorte na linha " + std::to_string(numLinha));
        }
        Boicorte* b = new Boicorte(id, peso, idade, 0, 0);
        b->setFaseEngorda(eng != 0);
        b->setrendimentoCarcaca(rendimento);
        novoAnimal = b;
    }
    else if (tipo == "bezerro") {
        char sexo;
        double peso;
        int idade, desm;
        if (!(campos >> sexo >> peso >> idade >> desm)) {
            throw std::runtime_error("Dados invalidos para bezerro na linha " + std::to_string(numLinha));
        }
        char sexoFmt = static_cast<char>(std::toupper(static_cast<unsigned char>(sexo)));
        bool desmamado = (desm != 0);
        double consumoLeite = desmamado ? 0.0 : CONSUMO_LEITE_PADRAO;
        int idadeDesmame = desmamado ? (idade >= IDADE_DESMAME_MINIMA ? idade : IDADE_DESMAME_MINIMA) : 0;
        novoAnimal = new Bezerro(id, sexoFmt, peso, idade, 0, 0, nullptr, consumoLeite, GANHO_PESO_PADRAO, idadeDesmame, desmamado);
    }
    else {
        throw std::runtime_error("Tipo de animal desconhecido na linha " + std::to_string(numLinha));
    }

    return novoAnimal;
}

// importa o lote .txt linha a linha
ResumoImportacao ParserPlanilha::importarLote(std::istream& fonte, Farm& fazenda) {
    ResumoImportacao resumo;
    std::string linha;
    int linhaAtual = 0;

    while (std::getline(fonte, linha)) {
        linhaAtual++;
        if (!linha.empty() && linha[linha.size() - 1] == '\r') {
            linha.erase(linha.size() - 1);
        }
        if (linha.empty() || linha[0] == '#') {
            continue;
        }

        std::istringstream iss(linha);
        std::string comando;
        if (!(iss >> comando)) {
            continue;
        }

        if (comando == "ANCESTRAL") {
            SnapshotAncestral snap;
            if (!snap.ler(iss)) {
                throw std::runtime_error("Dados invalidos para ancestral na linha " + std::to_string(linhaAtual));
            }
            fazenda.registrarOuAtualizarAncestral(snap);
            resumo.ancestrais++;
        }
        else if (comando == "AREA") {
            std::string nomeArea, estadoPasto;
            double hectares;
            if (!(iss >> nomeArea >> estadoPasto >> hectares)) {
                throw std::runtime_error("Erro de formato na linha " + std::to_string(linhaAtual));
            }
            nomeArea = sublinhadoParaEspaco(nomeArea);
            estadoPasto = sublinhadoParaEspaco(estadoPasto);

            if (fazenda.buscarArea(nomeArea) == nullptr) {
                Area* novaArea = new Area(nomeArea, estadoPasto, hectares);
                try {
                    fazenda.adicionarArea(novaArea, true);
                    resumo.areas++;
                } catch (...) {
                    delete novaArea;
                    throw;
                }
            }
        }
        else if (comando == "ANIMAL") {
            std::string nomeArea, tipo, idToken;
            if (!(iss >> nomeArea >> tipo >> idToken)) {
                throw std::runtime_error("Erro de formato na linha " + std::to_string(linhaAtual));
            }
            nomeArea = sublinhadoParaEspaco(nomeArea);

            std::string id = (idToken == "AUTO") ? fazenda.gerarProximoId(tipo) : idToken;
            Animal* novoAnimal = nullptr;

            try {
                novoAnimal = construirAnimal(tipo, id, iss, linhaAtual);

                std::string idPai, idMae;
                if (iss >> idPai >> idMae) {
                    if (idPai != "_") {
                        novoAnimal->setIdPai(idPai);
                    }
                    if (idMae != "_") {
                        novoAnimal->setIdMae(idMae);
                    }
                    SnapshotAncestral snapPai;
                    SnapshotAncestral snapMae;
                    if (snapPai.ler(iss)) {
                        fazenda.registrarOuAtualizarAncestral(snapPai);
                        resumo.ancestrais++;
                    }
                    if (snapMae.ler(iss)) {
                        fazenda.registrarOuAtualizarAncestral(snapMae);
                        resumo.ancestrais++;
                    }
                }

                fazenda.adicionarAnimalNaArea(nomeArea, novoAnimal, true);
                resumo.animais++;
            } catch (...) {
                delete novoAnimal;
                throw;
            }
        }
    }

    std::cout << "Recalculando scores geneticos..." << std::flush;
    fazenda.recalcularScoresGeneticos();
    std::cout << " Concluido!\n";
    std::cout << "Importacao concluida! Areas criadas: " << resumo.areas
              << " | Animais importados: " << resumo.animais << "\n";
    return resumo;
}

// csv e convertido na memoria antes de importar
ResumoImportacao ParserPlanilha::importarArquivo(const std::string& caminho, Farm& fazenda) {
    std::ifstream arquivo(caminho);
    if (!arquivo.is_open()) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo: " + caminho);
    }
    std::cout << "Importando arquivo '" << caminho << "', aguarde...\n" << std::flush;

    if (!ehArquivoCsv(caminho)) {
        return importarLote(arquivo, fazenda);
    }
    std::ostringstream convertido;
    ResumoImportacao lido = converterCsv(arquivo, convertido);
    std::cout << "CSV convertido na memoria (" << lido.areas << " areas, " << lido.animais << " animais)\n";
    std::istringstream fonte(convertido.str());
    return importarLote(fonte, fazenda);
}

namespace {
    // o Excel grava BOM no inicio do csv utf-8
    const char BOM_UTF8[] = "\xEF\xBB\xBF";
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
    bool ehEspaco(char c, char sep) {
        return c == ' ' || (c == '\t' && sep != '\t');
    }
    // detecta virgula, ponto e virgula ou tab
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
    // le uma celula respeitando aspas
    bool proximaCelula(const std::string& linha, std::string::size_type& pos, char sep,
                       std::string& celula, int numLinha) {
        celula.clear();
        const std::string::size_type n = linha.size();
        while (pos < n && ehEspaco(linha[pos], sep)) {
            pos++;
        }
        if (pos < n && linha[pos] == '"') {
            pos++;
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
            pos++;
            return true;
        }
        return false;
    }
    // aceita decimal brasileiro quando a virgula nao e o separador
    bool pareceNumeroComVirgula(const std::string& texto) {
        int virgulas = 0, digitos = 0;
        int digitosNoGrupo = 0;
        bool viuPonto = false;
        for (std::string::size_type i = 0; i < texto.size(); ++i) {
            const char c = texto[i];
            if (c == ',') {
                if (viuPonto && digitosNoGrupo != 3) {
                    return false;
                }
                virgulas++;
            } else if (c == '.') {
                if (virgulas > 0 || digitosNoGrupo == 0 || (viuPonto && digitosNoGrupo != 3)) {
                    return false;
                }
                viuPonto = true;
                digitosNoGrupo = 0;
            } else if (std::isdigit(static_cast<unsigned char>(c))) {
                digitos++;
                digitosNoGrupo++;
            } else if (!((c == '-' || c == '+') && i == 0)) {
                return false;
            }
        }
        return virgulas == 1 && digitos >= 1;
    }
    // normaliza decimal e troca espacos por underscore
    void normalizarCelula(std::string& celula, char sep) {
        if (sep != ',' && pareceNumeroComVirgula(celula)) {
            celula.erase(std::remove(celula.begin(), celula.end(), '.'), celula.end());
            std::replace(celula.begin(), celula.end(), ',', '.');
        }
        std::replace(celula.begin(), celula.end(), ' ', '_');
        std::replace(celula.begin(), celula.end(), '\t', '_');
    }
    // campos fixos por tipo de animal
    int celulasFixasAnimal(const std::string& tipo) {
        if (tipo == "touro") {
            return 7;
        }
        if (tipo == "vaca" || tipo == "boicorte" || tipo == "bezerro") {
            return 8;
        }
        return 0;
    }
    // colunas opcionais vazias valem zero
    bool colunaVaziaValeZero(const std::string& tipo, int indice) {
        if (tipo == "vaca") {
            return indice == 6 || indice == 7;
        }
        if (tipo == "boicorte") {
            return indice == 6;
        }
        if (tipo == "bezerro") {
            return indice == 7;
        }
        return false;
    }
    int quantosUnderscoresFaltam(const std::string& comando, int fixas, int ultimo) {
        int inicioBloco = 0;
        if (comando == "ANCESTRAL") {
            inicioBloco = 1;
            if (ultimo - inicioBloco >= 8) {
                return 0;
            }
        } else if (comando == "ANIMAL") {
            if (ultimo == fixas) {
                return 1;
            }
            inicioBloco = fixas + 2;
            if (ultimo > fixas + 17) {
                return 0;
            }
        } else {
            return 0;
        }
        if (ultimo < inicioBloco) {
            return 0;
        }
        const int posicao = (ultimo - inicioBloco) % 8;
        return (posicao >= 5 && posicao < 7) ? 7 - posicao : 0;
    }
    std::string converterLinha(const std::string& linha, char sep, int numLinha,
                               bool primeiraDeDados, std::string& comando) {
        std::string saida, celula, tipoAnimal;
        std::string::size_type pos = 0;
        int indice = 0, ultimo = 0, vazias = 0, fixas = 0;
        bool haMais = true;
        comando.clear();
        while (haMais) {
            haMais = proximaCelula(linha, pos, sep, celula, numLinha);
            normalizarCelula(celula, sep);
            if (indice == 0) {
                if (primeiraDeDados && minuscula(celula) == "comando") {
                    return "# " + linha;
                }
                comando = maiuscula(celula);
                if (comando != "AREA" && comando != "ANCESTRAL" && comando != "ANIMAL") {
                    erroCsv(numLinha, "comando desconhecido '" + celula + "' na primeira coluna (use AREA, ANCESTRAL ou ANIMAL)");
                }
                saida = comando;
            } else {
                if (indice == 2 && comando == "ANIMAL") {
                    celula = minuscula(celula);
                    tipoAnimal = celula;
                    fixas = celulasFixasAnimal(celula);
                    if (fixas == 0) {
                        erroCsv(numLinha, "tipo de animal desconhecido '" + celula + "' (use vaca, touro, boicorte ou bezerro)");
                    }
                }
                if (celula.empty() && comando == "ANIMAL" && colunaVaziaValeZero(tipoAnimal, indice)) {
                    celula = "0";
                }
                if (celula.empty()) {
                    vazias++;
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
// converte csv para o formato do lote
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
            txt << linha << '\n';
            continue;
        }
        if (linha.find_first_not_of(" \t,;") == std::string::npos) {
            txt << '\n';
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
// extensao .csv sem diferenciar maiusculas
bool ParserPlanilha::ehArquivoCsv(const std::string& caminho) {
    const std::string::size_type ponto = caminho.find_last_of('.');
    if (ponto == std::string::npos) {
        return false;
    }
    return minuscula(caminho.substr(ponto)) == ".csv";
}