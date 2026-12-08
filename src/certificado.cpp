#include "certificado.hpp"
#include "farm.hpp"
#include "vaca.hpp"
#include "touro.hpp"
#include "bezerro.hpp"
#include "boicorte.hpp"

#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace {
    const int LIMITE_GERACOES = 20;
    const char* const PASTA_PADRAO = "./certificados";

    std::string rotuloGeracao(int nivel, const std::string& lado) {
        if (nivel == 1) return lado;
        if (nivel == 2) return "Avo (" + lado + ")";
        if (nivel == 3) return "Bisavo (" + lado + ")";
        return "Geracao " + std::to_string(nivel) + " (" + lado + ")";
    }

    std::string simNao(bool valor) {
        return valor ? "Sim" : "Nao";
    }

    std::string dataHoraAtual() {
        std::time_t agora = std::time(nullptr);
        std::tm* local = std::localtime(&agora);
        if (local == nullptr) return "data indisponivel";
        char buffer[32];
        if (std::strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", local) == 0) return "data indisponivel";
        return buffer;
    }
}

std::string GerenciadorCertificado::nomeDeArquivoSeguro(const std::string& id) {
    std::string r = id;
    for (size_t i = 0; i < r.size(); i++) {
        unsigned char c = static_cast<unsigned char>(r[i]);
        bool permitido = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_';
        if (!permitido) r[i] = '_';
    }
    if (r.empty()) r = "sem_id";
    return r;
}

std::string GerenciadorCertificado::rotuloSexo(char sexo) {
    if (sexo == 'M' || sexo == 'm') return "Macho";
    if (sexo == 'F' || sexo == 'f') return "Femea";
    return "Nao informado";
}

std::string GerenciadorCertificado::formatarNumero(double valor, int casas) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(casas) << valor;
    return ss.str();
}

std::string GerenciadorCertificado::dadosDaCategoria(const Animal* animal) {
    std::string s;

    if (const Vaca* v = dynamic_cast<const Vaca*>(animal)) {
        s += "Em lactacao: " + simNao(v->getEmLactacao()) + "\n";
        s += "Producao de leite atual: " + formatarNumero(v->getProducaoLeiteDia(), 2) + " L/dia\n";
        s += "Ultima producao conhecida: " + formatarNumero(v->getUltimaProducaoLeiteDia(), 2) + " L/dia\n";
        s += "Prenha: " + simNao(v->getPrenha()) + "\n";
        if (!v->getIdTouroPai().empty()) s += "Touro da cobertura atual: " + v->getIdTouroPai() + "\n";
    }
    else if (const Touro* t = dynamic_cast<const Touro*>(animal)) {
        s += "Valor da dose de semen: R$ " + formatarNumero(t->getValorDoseSemen(), 2) + "\n";
        s += "Doses em estoque: " + std::to_string(t->getDosesEstoque()) + "\n";
        s += "Coberturas realizadas: " + std::to_string(t->getQtdCoberturas()) + "\n";
    }
    else if (const Bezerro* b = dynamic_cast<const Bezerro*>(animal)) {
        s += "Desmamado: " + simNao(b->getDesmamado()) + "\n";
        s += "Idade prevista de desmame: " + std::to_string(b->getIdadeDesmameMeses()) + " meses\n";
        s += "Consumo de leite: " + formatarNumero(b->getConsumoLeiteLitros(), 2) + " L/dia\n";
    }
    else if (const Boicorte* c = dynamic_cast<const Boicorte*>(animal)) {
        s += "Fase de engorda: " + simNao(c->getFaseEngorda()) + "\n";
        s += "Rendimento de carcaca: " + formatarNumero(c->getrendimentoCarcaca(), 2) + "\n";
        s += "Meta de peso para abate: " + formatarNumero(c->getmetaAbatePeso(), 2) + " kg\n";
        s += "Pronto para abate: " + simNao(c->prontoAbate()) + "\n";
    }

    if (s.empty()) s = "Sem dados especificos para esta categoria.\n";
    return s;
}

void GerenciadorCertificado::escreverNoDaArvore(std::string& saida, const Farm& fazenda, const std::string& id,
                                                const std::string& lado, int nivel) {
    if (id.empty() || nivel > LIMITE_GERACOES) return;

    std::string indent(nivel * 2, ' ');
    std::string rotulo = rotuloGeracao(nivel, lado);
    const SnapshotAncestral* snap = fazenda.buscarAncestral(id);

    if (snap == nullptr || !snap->get_Registrado()) {
        saida += indent + rotulo + ": " + id + " (sem registro detalhado)\n";
        return;
    }

    saida += indent + rotulo + ": " + snap->get_id()
           + " | Sexo: " + rotuloSexo(snap->get_Sexo())
           + " | Peso: " + formatarNumero(snap->get_UltimoPeso(), 2) + " kg"
           + " | Idade: " + std::to_string(snap->getUltimaIdadeMeses()) + "m"
           + " | Score base: " + formatarNumero(snap->get_ScoreBase(), 2)
           + " | Status: " + (snap->get_Status().empty() ? "desconhecido" : snap->get_Status()) + "\n";

    escreverNoDaArvore(saida, fazenda, snap->getIdPai(), "Pai", nivel + 1);
    escreverNoDaArvore(saida, fazenda, snap->getIdMae(), "Mae", nivel + 1);
}

// arvore genealogica a partir da tabela de ancestrais
std::string GerenciadorCertificado::formatarArvoreGenealogica(const Farm& fazenda, const Animal* animal) {
    if (animal == nullptr) throw std::invalid_argument("Animal invalido (nulo).");

    if (animal->getPai().empty() && animal->getMae().empty()) {
        return "  Nenhum ancestral registrado.\n";
    }

    std::string saida;
    escreverNoDaArvore(saida, fazenda, animal->getPai(), "Pai", 1);
    escreverNoDaArvore(saida, fazenda, animal->getMae(), "Mae", 1);
    return saida;
}

// texto do certificado com dados e arvore
std::string GerenciadorCertificado::gerarTexto(const Farm& fazenda, Animal* animal) {
    if (animal == nullptr) throw std::invalid_argument("Animal invalido (nulo).");
    if (animal->getQuarentena()) {
        throw std::runtime_error("Animal '" + animal->getId() + "' esta em quarentena: certificado nao pode ser emitido.");
    }

    HistoricoSanitario& hist = animal->getHistorico();
    std::string s;

    s += "==================================================\n";
    s += "         CERTIFICADO ZOOTECNICO DO ANIMAL\n";
    s += "==================================================\n";
    s += "Emitido em: " + dataHoraAtual() + "\n\n";

    s += "--- IDENTIFICACAO ---\n";
    s += "ID: " + animal->getId() + "\n";
    s += "Categoria: " + animal->getTipo() + "\n";
    s += "Sexo: " + rotuloSexo(animal->getSexo()) + "\n";
    s += "Idade: " + std::to_string(animal->getIdadeMeses()) + " meses\n";
    s += "Peso atual: " + formatarNumero(animal->getPeso(), 2) + " kg\n";
    if (animal->getPesoNascimento() > 0.0) {
        s += "Peso ao nascer: " + formatarNumero(animal->getPesoNascimento(), 2) + " kg\n";
    }
    s += "Ganho medio de peso: " + formatarNumero(animal->getGanhoMedioPeso(), 3) + " kg/dia\n";
    s += "Temperamento: " + (animal->getTemperamento().empty() ? std::string("Nao informado") : animal->getTemperamento()) + "\n\n";

    s += "--- DADOS DA CATEGORIA ---\n";
    s += dadosDaCategoria(animal) + "\n";

    s += "--- SAUDE ---\n";
    s += "Estado de saude: " + (animal->getEstadoSaude().empty() ? std::string("Nao informado") : animal->getEstadoSaude()) + "\n";
    s += "Em quarentena: " + simNao(animal->getQuarentena()) + "\n";
    s += "Vacinas aplicadas (total): " + std::to_string(animal->getQtdvacinas()) + "\n";
    s += "Aplicacoes no historico sanitario: " + std::to_string(hist.get_QuantidadeAtual()) + "\n";
    s += "Dias de carencia restantes: " + std::to_string(hist.get_DiasCarenciaRestantes()) + "\n";
    s += "Custo sanitario acumulado: R$ " + formatarNumero(hist.get_CustoTotal(), 2) + "\n\n";

    s += "--- GENETICA E VALOR ---\n";
    s += "Score base: " + formatarNumero(animal->getScoreBase(), 2) + "\n";
    s += "Ajuste por descendentes: " + formatarNumero(animal->getAjusteDescendentes(), 2) + "\n";
    s += "Score genetico: " + formatarNumero(animal->getScoreGenetico(), 2) + "\n";
    s += "Valor de venda sugerido: R$ " + formatarNumero(animal->getValorVendaSugerido(), 2) + "\n\n";

    s += "--- GENEALOGIA ---\n";
    s += "Pai: " + (animal->getPai().empty() ? std::string("Nao registrado") : animal->getPai()) + "\n";
    s += "Mae: " + (animal->getMae().empty() ? std::string("Nao registrada") : animal->getMae()) + "\n";
    s += "Filhos registrados (" + std::to_string(animal->getQtdFilhos()) + "): ";
    if (animal->getQtdFilhos() == 0 || animal->getFilhos() == nullptr) {
        s += "Nenhum";
    } else {
        std::string* filhos = animal->getFilhos();
        for (int i = 0; i < animal->getQtdFilhos(); i++) {
            if (i > 0) s += ", ";
            s += filhos[i];
        }
    }
    s += "\n\nArvore genealogica:\n";
    s += formatarArvoreGenealogica(fazenda, animal);
    s += "\n==================================================\n";

    return s;
}

// grava o certificado em arquivo na pasta indicada
std::string GerenciadorCertificado::emitirCertificado(const Farm& fazenda, Animal* animal, const std::string& pasta) {
    std::string texto = gerarTexto(fazenda, animal);

    std::error_code ec;
    std::filesystem::create_directories(pasta, ec);
    if (ec) {
        throw std::runtime_error("Nao foi possivel criar a pasta '" + pasta + "': " + ec.message());
    }

    std::string caminho = pasta + "/certificado_" + nomeDeArquivoSeguro(animal->getId()) + ".txt";
    std::ofstream arq(caminho);
    if (!arq.is_open()) {
        throw std::runtime_error("Nao foi possivel criar o arquivo '" + caminho + "'.");
    }
    arq << texto;
    arq.close();
    if (arq.fail()) {
        throw std::runtime_error("Falha ao gravar o arquivo '" + caminho + "'.");
    }
    return caminho;
}

std::string GerenciadorCertificado::emitirCertificado(const Farm& fazenda, Animal* animal) {
    return emitirCertificado(fazenda, animal, PASTA_PADRAO);
}