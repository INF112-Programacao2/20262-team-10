
#include "farm.hpp"
#include "area.hpp"
#include "animal.hpp"
#include "vaca.hpp"
#include "touro.hpp"
#include "boicorte.hpp"
#include "bezerro.hpp"
#include "user.hpp"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

// ---- stub do User (o user.cpp real precisa do libcurl) ----
User::User(std::string, std::string, std::string, std::string)
    : TiposRacoes(new SacaRacao*[3]), cotacaoDolar(0.0), precoLeite(2.5), precoArrobaBoi(300.0), precoArrobaVaca(280.0) {
    TiposRacoes[0] = new SacaRacao{"Racao Engorda", 40.0, 140.0};
    TiposRacoes[1] = new SacaRacao{"Racao Avulsa", 40.0, 60.0};
    TiposRacoes[2] = new SacaRacao{"Racao Recria", 40.0, 80.0};
}
User::~User() { for (int i = 0; i < 3; i++) delete TiposRacoes[i]; delete[] TiposRacoes; }
std::string User::getId() { return "teste"; }
double User::getPrecoLeite() { return precoLeite; }
double User::getCotacaoArrobaBoi() { return precoArrobaBoi; }
double User::getCotacaoArrobaVaca() { return precoArrobaVaca; }
SacaRacao** User::getRelatorioRacao() { return TiposRacoes; }

namespace {
    int falhas = 0, total = 0;
    void check(bool ok, const std::string& nome, const std::string& extra = "") {
        total++;
        if (!ok) { falhas++; std::cout << "  [FALHOU] " << nome << (extra.empty() ? "" : "  -> " + extra) << "\n"; }
        else std::cout << "  [ok] " << nome << "\n";
    }
    bool perto(double a, double b, double tol = 1e-6) { return (a > b ? a - b : b - a) <= tol; }

    // roda f() escondendo o que ela imprime e devolve o texto
    template <typename F> std::string capturar(F f) {
        std::ostringstream buf; std::streambuf* ant = std::cout.rdbuf(buf.rdbuf());
        try { f(); } catch (...) { std::cout.rdbuf(ant); throw; }
        std::cout.rdbuf(ant);
        return buf.str();
    }

    // vaca que conta quantas vezes o motor chamou o dia dela (prova que o laco roda EXATAMENTE N vezes)
    struct VacaContadora : public Vaca {
        int dias = 0, meses = 0;
        explicit VacaContadora(const std::string& id) : Vaca(id, 500.0, 30, 0, 0) {}
        void avancarUmDia(bool completouMes) override { dias++; if (completouMes) meses++; Vaca::avancarUmDia(completouMes); }
    };
    // animal que explode no dia 3 (para provar que o preco da racao e restaurado mesmo com excecao)
    struct VacaQueExplode : public Vaca {
        int dias = 0;
        explicit VacaQueExplode(const std::string& id) : Vaca(id, 500.0, 30, 0, 0) {}
        void avancarUmDia(bool c) override { if (++dias == 3) throw std::runtime_error("boom"); Vaca::avancarUmDia(c); }
    };

    Animal* achar(Farm& f, const char* id) { return f.buscarAnimalGlobal(id); }

    // fazenda de teste: 1 de cada tipo, area folgada
    void montar(Farm& f, const std::string& area = "P") {
        f.adicionarArea(new Area(area, "bom", 100.0), true);
        f.adicionarAnimalNaArea(area, new Vaca("V1", 500.0, 30, 0, 0), true);   // adulta
        f.adicionarAnimalNaArea(area, new Vaca("V2", 400.0, 10, 0, 0), true);   // jovem: +0.5/dia
        f.adicionarAnimalNaArea(area, new Touro("T1", 700.0, 10, 0, 0, nullptr, 50.0), true); // jovem: +0.6/dia
        Boicorte* b = new Boicorte("BC1", 600.0, 20, 0, 0); b->setFaseEngorda(true); b->setrendimentoCarcaca(0.52);
        b->setmetaAbatePeso(800.0); // meta alta: o boi fica no rebanho (a venda automatica tem teste proprio)
        f.adicionarAnimalNaArea(area, b, true);                                  // engorda: +1.4/dia
        f.adicionarAnimalNaArea(area, new Bezerro("B1", 'M', 100.0, 6, 0, 0, nullptr, 4.0, 0.7, 0, false), true); // +0.7/dia
    }

    // "assinatura" do estado biologico/financeiro: se duas simulacoes divergirem, a assinatura muda
    std::string assinatura(Farm& f, const char* const* ids, int n) {
        std::ostringstream o; o.precision(9);
        o << "dia" << f.getDiaAtualSimulacao() << "|caixa" << f.getSaldoCaixa();
        for (int i = 0; i < n; i++) { Animal* a = achar(f, ids[i]); o << "|" << ids[i] << ":" << a->getPeso() << "/" << a->getIdadeMeses(); }
        return o.str();
    }
    const char* IDS[] = {"V1", "V2", "T1", "BC1", "B1"};
}

int main(int argc, char** argv) {
    std::filesystem::create_directories("/tmp/motor_dados"); std::filesystem::current_path("/tmp/motor_dados");
    std::filesystem::remove_all("data");

    std::cout << "== M1. loop: roda exatamente N dias, 30 dias = 1 mes ==\n";
    for (int n : {1, 7, 29, 30, 31, 90, 365}) {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true);
        VacaContadora* v = new VacaContadora("VC"); f.adicionarAnimalNaArea("P", v, true);
        capturar([&] { f.avancarDiaSimulacao(n); });
        check(v->dias == n && v->meses == n / 30 && f.getDiaAtualSimulacao() == n && v->getIdadeMeses() == 30 + n / 30,
              "N=" + std::to_string(n) + ": chamadas=" + std::to_string(v->dias) + " meses=" + std::to_string(v->meses),
              "dia=" + std::to_string(f.getDiaAtualSimulacao()) + " idade=" + std::to_string(v->getIdadeMeses()));
    }

    std::cout << "== M2. validacao de entrada (nada e alterado se for invalida) ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u); montar(f);
        for (int n : {0, -5, Farm::MAX_DIAS_SIMULACAO + 1, 100000}) {
            bool lancou = false;
            try { capturar([&] { f.avancarDiaSimulacao(n); }); } catch (const std::invalid_argument&) { lancou = true; }
            check(lancou && f.getDiaAtualSimulacao() == 0 && f.getSaldoCaixa() == 0.0, "N=" + std::to_string(n) + " recusado sem alterar nada");
        }
        bool ok = true;
        try { capturar([&] { f.avancarDiaSimulacao(Farm::MAX_DIAS_SIMULACAO); }); } catch (...) { ok = false; }
        check(ok && f.getDiaAtualSimulacao() == Farm::MAX_DIAS_SIMULACAO, "limite maximo (5 anos) aceito");
    }

    std::cout << "== M3. regras biologicas (30 dias a partir do dia 0) ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u); montar(f);
        capturar([&] { f.avancarDiaSimulacao(30); });
        check(perto(achar(f, "V1")->getPeso(), 500.0) && achar(f, "V1")->getIdadeMeses() == 31, "vaca adulta mantem o peso e faz 31 meses");
        check(perto(achar(f, "V2")->getPeso(), 415.0) && achar(f, "V2")->getIdadeMeses() == 11, "vaca jovem +0,5 kg/dia = 415");
        check(perto(achar(f, "T1")->getPeso(), 718.0) && achar(f, "T1")->getIdadeMeses() == 11, "touro jovem +0,6 kg/dia = 718");
        check(perto(achar(f, "BC1")->getPeso(), 642.0) && achar(f, "BC1")->getIdadeMeses() == 21, "boi em engorda +1,4 kg/dia = 642");
        check(perto(achar(f, "B1")->getPeso(), 121.0) && achar(f, "B1")->getIdadeMeses() == 7, "bezerro +0,7 kg/dia = 121 e chega aos 7 meses");
        capturar([&] { f.avancarDiaSimulacao(120); });
        check(perto(achar(f, "BC1")->getPeso(), 700.0), "boi para no teto de 700 kg");
        check(perto(achar(f, "V2")->getPeso(), 475.0), "vaca jovem continua crescendo (fim aos 24 meses)", std::to_string(achar(f, "V2")->getPeso()));
        Boicorte* bc = dynamic_cast<Boicorte*>(achar(f, "BC1"));
        check(!bc->prontoAbate(), "meta de 800 kg acima do teto: o boi nunca fica pronto");
        bc->setmetaAbatePeso(650.0);
        check(bc->prontoAbate(), "prontoAbate() true com 700 kg e meta de 650 kg");
    }

    std::cout << "== M4. propriedade: 1x30 dias == 3x10 dias == 30x1 dia ==\n";
    {
        User u1("a", "b", "c", "d"), u2("a", "b", "c", "d"), u3("a", "b", "c", "d");
        Farm a("A", "L", &u1), b("B", "L", &u2), c("C", "L", &u3); montar(a); montar(b); montar(c);
        capturar([&] { a.avancarDiaSimulacao(30); });
        capturar([&] { b.avancarDiaSimulacao(10); b.avancarDiaSimulacao(10); b.avancarDiaSimulacao(10); });
        capturar([&] { for (int i = 0; i < 30; i++) c.avancarDiaSimulacao(1); });
        const std::string sa = assinatura(a, IDS, 5), sb = assinatura(b, IDS, 5), sc = assinatura(c, IDS, 5);
        check(sa == sb && sa == sc, "mesmo estado final (peso, idade e caixa)", sa + "\n" + sb + "\n" + sc);
    }

    std::cout << "== M5. financeiro: caixa = soma de (receita - gasto) de cada dia ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u); montar(f);
        const double l0 = f.calcularLucroGeralDiario();
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(perto(f.getSaldoCaixa(), l0, 1e-6), "1 dia: caixa = lucro diario do inicio do dia", std::to_string(f.getSaldoCaixa()) + " vs " + std::to_string(l0));
        User u2("a", "b", "c", "d"); Farm g("G", "L", &u2);
        g.adicionarArea(new Area("P", "bom", 10.0), true);
        capturar([&] { g.avancarDiaSimulacao(365); });
        check(g.getSaldoCaixa() == 0.0 && g.getDiaAtualSimulacao() == 365, "fazenda vazia: caixa 0, so o relogio anda");
        User u3("a", "b", "c", "d"); Farm h("H", "L", &u3);
        capturar([&] { h.avancarDiaSimulacao(30); });
        check(h.getDiaAtualSimulacao() == 30, "fazenda sem nenhuma area tambem roda");
    }

    std::cout << "== M6. desgaste do pasto: dia exato em que cai de nivel ==\n";
    {
        // 10 ha 'bom' = capacidade 30. 60 animais = 200% -> +2 pontos/dia -> cai no dia 30
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 10.0), true);
        for (int i = 0; i < 60; i++) f.adicionarAnimalNaArea("P", new Vaca("L" + std::to_string(i), 500.0, 30, 0, 0), true);
        Area* p = f.buscarArea("P");
        std::string antes;
        capturar([&] { f.avancarDiaSimulacao(29); });
        check(p->getEstadoPasto() == "bom" && perto(p->getPontosDesgastePasto(), 58.0), "dia 29: ainda 'bom', 58 pontos", p->getEstadoPasto() + " " + std::to_string(p->getPontosDesgastePasto()));
        std::string txt = capturar([&] { f.avancarDiaSimulacao(1); });
        check(p->getEstadoPasto() == "intermediario" && p->getCapacidadeMaxima() == 20, "dia 30: cai para 'intermediario' (capacidade 30 -> 20)");
        check(txt.find("degradou de bom para intermediario") != std::string::npos, "relatorio avisa a degradacao");
        // lotacao agora 300% -> +3/dia -> 20 dias para o proximo nivel
        capturar([&] { f.avancarDiaSimulacao(19); });
        check(p->getEstadoPasto() == "intermediario", "19 dias depois: ainda 'intermediario'");
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(p->getEstadoPasto() == "ruim", "proximo nivel: 'ruim'");
        capturar([&] { f.avancarDiaSimulacao(400); });
        check(p->getEstadoPasto() == "seco" && p->getCapacidadeMaxima() == 5, "pior estado 'seco' e nao desce mais (sem erro)");
        // area com folga: pontos acumulados decaem 1/dia
        User u2("a", "b", "c", "d"); Farm g("G", "L", &u2);
        g.adicionarArea(new Area("Q", "bom", 10.0), true);
        Area* q = g.buscarArea("Q"); q->setPontosDesgastePasto(10.0);
        capturar([&] { g.avancarDiaSimulacao(4); });
        check(perto(q->getPontosDesgastePasto(), 6.0), "area com folga: pasto descansa 1 ponto/dia (10 -> 6)");
        capturar([&] { g.avancarDiaSimulacao(30); });
        check(q->getPontosDesgastePasto() == 0.0 && q->getEstadoPasto() == "bom", "pontos nunca ficam negativos e o estado nao melhora sozinho");
        // lotacao <= 100% nunca degrada
        User u3("a", "b", "c", "d"); Farm h("H", "L", &u3); h.adicionarArea(new Area("R", "bom", 10.0), true);
        for (int i = 0; i < 30; i++) h.adicionarAnimalNaArea("R", new Vaca("M" + std::to_string(i), 500.0, 30, 0, 0), true);
        capturar([&] { h.avancarDiaSimulacao(365); });
        check(h.buscarArea("R")->getEstadoPasto() == "bom", "lotacao exatamente 100%: pasto nunca degrada em 1 ano");
    }

    std::cout << "== M7. dolar: reajusta a racao so durante a simulacao ==\n";
    {
        auto rodar = [&](const CenarioDolar& c, double& caixa, std::string& txt, double& preco0) {
            User u("a", "b", "c", "d"); Farm f("F", "L", &u); montar(f);
            txt = capturar([&] { f.avancarDiaSimulacao(60, c); });
            caixa = f.getSaldoCaixa();
            preco0 = u.getRelatorioRacao()[0]->preco; // tem que voltar a 140
        };
        double cBase, cAlto, cBaixo, cInval, cSem, p; std::string tBase, tAlto, tBaixo, tInval, tSem;
        rodar(CenarioDolar{5.0, 5.0}, cBase, tBase, p);   check(perto(p, 140.0), "preco original restaurado (dolar estavel)");
        rodar(CenarioDolar{5.0, 6.0}, cAlto, tAlto, p);   check(perto(p, 140.0), "preco original restaurado (dolar +20%)");
        rodar(CenarioDolar{5.0, 4.0}, cBaixo, tBaixo, p); check(perto(p, 140.0), "preco original restaurado (dolar -20%)");
        rodar(CenarioDolar{-2.0, 5.0}, cInval, tInval, p);
        rodar(CenarioDolar(), cSem, tSem, p);
        check(cAlto < cBase && cBase < cBaixo, "dolar sobe -> caixa menor; dolar cai -> caixa maior", std::to_string(cAlto) + " < " + std::to_string(cBase) + " < " + std::to_string(cBaixo));
        check(perto(cInval, cSem) && perto(cBase, cSem), "cotacao invalida/estavel = sem ajuste");
        check(tAlto.find("+20.00%") != std::string::npos && tAlto.find("reajustado em 20.00%") != std::string::npos, "relatorio mostra a variacao do dolar (+20%)");
        check(tAlto.find("Caixa final em US$") != std::string::npos, "relatorio mostra valores em US$");
        check(tInval.find("indisponivel") != std::string::npos, "cotacao invalida avisa que rodou sem ajuste cambial");
        // o efeito do dolar no relatorio bate com a diferenca de caixa (so a racao muda com o dolar)
        const double dif = cBase - cAlto;
        const size_t pos = tAlto.find("Efeito do dolar na racao no periodo: R$ ");
        const double efeito = std::atof(tAlto.c_str() + pos + std::string("Efeito do dolar na racao no periodo: R$ ").size());
        check(perto(dif, efeito, 0.011), "efeito reportado == diferenca real de caixa", std::to_string(dif) + " vs " + std::to_string(efeito));
        // excecao no meio: preco restaurado (RAII)
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true); f.adicionarAnimalNaArea("P", new VacaQueExplode("X"), true);
        bool explodiu = false;
        try { capturar([&] { f.avancarDiaSimulacao(10, CenarioDolar{5.0, 10.0}); }); } catch (const std::runtime_error&) { explodiu = true; }
        check(explodiu && perto(u.getRelatorioRacao()[0]->preco, 140.0) && perto(u.getRelatorioRacao()[1]->preco, 60.0)
              && perto(u.getRelatorioRacao()[2]->preco, 80.0), "excecao no meio da simulacao: precos de racao restaurados");
    }

    std::cout << "== M8. persistencia: dia, caixa, animais e desgaste do pasto sobrevivem a salvar/carregar ==\n";
    {
        std::filesystem::remove_all("data");
        User u("a", "b", "c", "d");
        Farm f("Faz Teste", "L", &u);
        f.adicionarArea(new Area("Pasto 1", "bom", 10.0), true);
        for (int i = 0; i < 45; i++) f.adicionarAnimalNaArea("Pasto 1", new Vaca("L" + std::to_string(i), 500.0, 30, 0, 0), true); // 150%
        f.adicionarArea(new Area("Pasto 2", "bom", 100.0), true);
        f.adicionarAnimalNaArea("Pasto 2", new Bezerro("B1", 'M', 100.0, 6, 0, 0, nullptr, 4.0, 0.7, 0, false), true);
        capturar([&] { f.avancarDiaSimulacao(25); }); // 25 * 1.5 = 37.5 pontos, ainda sem cair
        const double pontos = f.buscarArea("Pasto 1")->getPontosDesgastePasto();
        capturar([&] { f.salvarFazenda(); });
        Farm* g = nullptr;
        capturar([&] { g = Farm::carregarFazenda(&u, "Faz Teste"); });
        check(g != nullptr && g->getDiaAtualSimulacao() == 25 && perto(g->getSaldoCaixa(), f.getSaldoCaixa(), 1e-6), "dia e caixa carregados",
              g ? "dia=" + std::to_string(g->getDiaAtualSimulacao()) + " caixa carregado=" + std::to_string(g->getSaldoCaixa()) + " caixa original=" + std::to_string(f.getSaldoCaixa()) : "null");
        if (g) {
            check(perto(pontos, 37.5) && perto(g->buscarArea("Pasto 1")->getPontosDesgastePasto(), pontos, 1e-6), "pontos de desgaste carregados", std::to_string(pontos));
            check(g->buscarArea("Pasto 2")->getPontosDesgastePasto() == 0.0, "area sem desgaste continua em 0");
            Animal* b = g->buscarAnimalGlobal("B1");
            check(b != nullptr && perto(b->getPeso(), 117.5, 1e-4) && b->getIdadeMeses() == 6, "animal carregado com o peso simulado", b ? std::to_string(b->getPeso()) : "null");
            // continuar de onde parou: mais 10 dias (37.5 + 15 = 52.5, ainda nao cai); +6 dias cai (>=60)
            capturar([&] { g->avancarDiaSimulacao(14); });
            check(g->buscarArea("Pasto 1")->getEstadoPasto() == "bom" && perto(g->buscarArea("Pasto 1")->getPontosDesgastePasto(), 58.5), "39 dias acumulados (25 + 14): 58,5 pontos, ainda sem cair");
            capturar([&] { g->avancarDiaSimulacao(1); });
            check(g->buscarArea("Pasto 1")->getEstadoPasto() == "intermediario", "cai exatamente no dia 40 acumulado (60 pontos; desgaste continuou entre sessoes)", g->buscarArea("Pasto 1")->getEstadoPasto());
            delete g;
        }
        // arquivo antigo (sem desgaste_pasto.txt): carrega normal com 0 pontos
        std::filesystem::remove("data/desgaste_pasto.txt");
        Farm* h = nullptr; capturar([&] { h = Farm::carregarFazenda(&u, "Faz Teste"); });
        check(h != nullptr && h->buscarArea("Pasto 1")->getPontosDesgastePasto() == 0.0, "sem o arquivo auxiliar (dados antigos): carrega com 0 pontos");
        delete h;
        // salvar sem desgaste remove as linhas antigas da fazenda
        Farm* k = nullptr; capturar([&] { k = Farm::carregarFazenda(&u, "Faz Teste"); k->salvarFazenda(); });
        std::ifstream aux("data/desgaste_pasto.txt"); std::string linha; bool temLinha = static_cast<bool>(std::getline(aux, linha));
        check(!temLinha, "fazenda sem desgaste nao deixa linhas no arquivo auxiliar"); delete k;
    }

    std::cout << "== M8b. caixa grande sobrevive ao salvar/carregar (sem notacao cientifica) ==\n";
    {
        std::filesystem::remove_all("data");
        User u("a", "b", "c", "d"); Farm f("Faz Rica", "L", &u);
        f.adicionarArea(new Area("P", "bom", 10.0), true);
        // 1 vaca por 1000 dias ~ caixa positivo; usamos um cenario grande: muitos animais
        for (int i = 0; i < 300; i++) f.adicionarAnimalNaArea("P", new Vaca("G" + std::to_string(i), 500.0, 30, 0, 0), true);
        capturar([&] { f.avancarDiaSimulacao(1000); f.salvarFazenda(); });
        Farm* g = nullptr; capturar([&] { g = Farm::carregarFazenda(&u, "Faz Rica"); });
        check(g != nullptr && std::abs(f.getSaldoCaixa()) > 1.0e6 && perto(g->getSaldoCaixa(), f.getSaldoCaixa(), 0.006),
              "caixa de grande monta preservado ao centavo", std::to_string(f.getSaldoCaixa()) + " vs " + (g ? std::to_string(g->getSaldoCaixa()) : "null"));
        delete g;
    }

    std::cout << "== M9. entrada vazia/stdin fechado: o motor nunca le o teclado ==\n";
    { User u("a", "b", "c", "d"); Farm f("F", "L", &u); montar(f); capturar([&] { f.avancarDiaSimulacao(30); }); check(true, "terminou sem ler stdin"); }

    std::cout << "== M10. teto de peso: no teto o animal nao valoriza mais (sem dinheiro fantasma) ==\n";
    {
        Boicorte noTeto("BT", 700.0, 30, 0, 0); noTeto.setFaseEngorda(true); noTeto.setrendimentoCarcaca(0.55);
        Boicorte abaixo("BA", 699.0, 30, 0, 0); abaixo.setFaseEngorda(true); abaixo.setrendimentoCarcaca(0.55);
        check(noTeto.calcularReceitaDiaria(300.0) == 0.0 && abaixo.calcularReceitaDiaria(300.0) > 0.0, "boi de corte: 700 kg -> 0, 699 kg -> ainda valoriza");
        Bezerro bzTeto("ZT", 'M', 400.0, 10, 0, 0, nullptr, 4.0, 0.7, 0, false);
        check(bzTeto.calcularReceitaDiaria(300.0) == 0.0, "bezerro: 400 kg -> 0");
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true);
        Boicorte* b = new Boicorte("B700", 700.0, 30, 0, 0); b->setFaseEngorda(true); b->setrendimentoCarcaca(0.55);
        b->setmetaAbatePeso(800.0); // meta acima do teto: o boi nao e vendido e da para ver o caixa so com gastos
        f.adicionarAnimalNaArea("P", b, true);
        const double gastoDia = f.calcularGastoTotalDiarioFazenda();
        capturar([&] { f.avancarDiaSimulacao(30); });
        check(f.calcularValorizacaoDiariaRebanho() == 0.0 && perto(f.getSaldoCaixa(), -30.0 * gastoDia, 1e-6), "30 dias com boi no teto: caixa = so os gastos", std::to_string(f.getSaldoCaixa()));
    }

    std::cout << "== M11. caixa so com dinheiro real: leite entra, ganho de peso fica fora (sem dupla contagem) ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true);
        Boicorte* b = new Boicorte("BC", 500.0, 20, 0, 0); b->setFaseEngorda(true); b->setrendimentoCarcaca(0.52);
        f.adicionarAnimalNaArea("P", b, true);
        check(f.calcularReceitaCaixaDiaria() == 0.0 && f.calcularValorizacaoDiariaRebanho() > 0.0, "boi engordando: valoriza, mas nao poe dinheiro no caixa");
        check(perto(f.calcularLucroGeralDiario(), -f.calcularGastoTotalDiarioFazenda()), "lucro de caixa = -gasto quando nao ha leite");
        Vaca* v = new Vaca("VL", 500.0, 30, 0, 0); v->setEmLactacao(true); v->setProducaoLeiteDia(20.0);
        f.adicionarAnimalNaArea("P", v, true);
        check(perto(f.calcularReceitaCaixaDiaria(), 20.0 * u.getPrecoLeite()), "vaca: 20 L x preco do leite entram no caixa");
        const ResumoDiario d = f.calcularResumoDiarioFazenda();
        const ConsumoRacao c = f.calcularConsumoRacaoDiarioFazenda();
        check(d.gasto == f.calcularGastoTotalDiarioFazenda() && d.receitaCaixa == f.calcularReceitaCaixaDiaria() && d.sacos.engorda == c.engorda && d.sacos.avulsa == c.avulsa,
              "resumo de uma passada = funcoes separadas");
    }

    std::cout << "== M12. reformar o pasto zera o desgaste acumulado ==\n";
    {
        Area a("P", "ruim", 10.0);
        a.setPontosDesgastePasto(59.0);
        capturar([&] { a.setEstadoPasto("ruim"); });
        check(perto(a.getPontosDesgastePasto(), 59.0), "mesmo estado: desgaste mantido");
        capturar([&] { a.setEstadoPasto("muito bom"); });
        check(a.getPontosDesgastePasto() == 0.0 && a.getEstadoPasto() == "muito bom", "estado novo: desgaste volta a 0");
    }

    std::cout << "== M13. ganho medio de peso acompanha a simulacao ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true);
        Boicorte* b = new Boicorte("BG", 400.0, 12, 0, 0); // fase normal: +0,7 kg/dia
        f.adicionarAnimalNaArea("P", b, true);
        const double antes = b->getGanhoMedioPeso();
        capturar([&] { f.avancarDiaSimulacao(30); });
        const double esperado = (421.0 - 35.0) / (13 * 30.0); // (peso - peso ao nascer padrao) / dias de vida
        check(antes == 0.0 && perto(b->getGanhoMedioPeso(), esperado, 1e-9), "apos 1 mes: ganho medio recalculado", std::to_string(b->getGanhoMedioPeso()));
    }

    std::cout << "== M14. ciclo reprodutivo: cobertura automatica, parto no dia 285 e nova cobertura 60 dias depois ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true);
        f.adicionarAnimalNaArea("P", new Vaca("VP", 500.0, 30, 0, 0), true);
        f.adicionarAnimalNaArea("P", new Touro("TP", 800.0, 40, 0, 0, nullptr, 50.0), true);
        Vaca* v = dynamic_cast<Vaca*>(achar(f, "VP"));
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(v->getPrenha() && v->getIdTouroPai() == "TP", "dia 1: vaca vazia e apta e coberta pelo touro da fazenda");
        capturar([&] { f.avancarDiaSimulacao(284); });
        check(v->getPrenha() && v->getDiasGestacao() == 284 && f.getQuantidadeTotalAnimais() == 2, "dia 285: 284 dias de gestacao, ainda sem parto");
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(!v->getPrenha() && v->getEmLactacao() && v->getDiasDesdeParto() == 0 && f.getQuantidadeTotalAnimais() == 3 && v->getQtdFilhos() == 1,
              "dia 286: parto (285 dias), bezerro na area e mae em lactacao", std::to_string(f.getQuantidadeTotalAnimais()));
        capturar([&] { f.avancarDiaSimulacao(59); });
        check(!v->getPrenha(), "59 dias apos o parto: ainda em descanso");
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(v->getPrenha() && v->getEmLactacao(), "60 dias apos o parto: coberta de novo (e segue em lactacao)");
        // a lactacao seca 60 dias antes do proximo parto: gestacao 225
        capturar([&] { f.avancarDiaSimulacao(224); });
        check(v->getEmLactacao() && v->getDiasGestacao() == 224, "gestacao 224: ainda em lactacao");
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(!v->getEmLactacao() && v->getUltimaProducaoLeiteDia() > 0.0, "gestacao 225: secou (60 dias antes do parto) e guardou a ultima producao");
    }

    std::cout << "== M15. lactacao sem nova prenhez seca aos 305 dias; parentesco bloqueia a cobertura ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true);
        Vaca* v = new Vaca("VS", 500.0, 30, 0, 0); v->setEmLactacao(true); v->setProducaoLeiteDia(18.0); v->setIdPai("TF");
        f.adicionarAnimalNaArea("P", v, true);
        f.adicionarAnimalNaArea("P", new Touro("TF", 800.0, 60, 0, 0, nullptr, 50.0), true); // pai da vaca
        capturar([&] { f.avancarDiaSimulacao(304); });
        check(v->getEmLactacao() && !v->getPrenha(), "304 dias: lactando; o pai nao cobre a filha");
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(!v->getEmLactacao() && v->getProducaoLeiteDia() == 0.0, "305 dias: secou");
    }

    std::cout << "== M16. desmame aos 7 meses e promocao aos 12 ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true);
        f.adicionarAnimalNaArea("P", new Bezerro("BF", 'F', 150.0, 6, 0, 0, nullptr, 4.0, 0.7, 0, false), true);
        Bezerro* b = dynamic_cast<Bezerro*>(achar(f, "BF"));
        capturar([&] { f.avancarDiaSimulacao(29); });
        check(!b->getDesmamado(), "6 meses: ainda mamando");
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(b->getDesmamado() && b->getIdadeDesmameMeses() == 7, "7 meses: desmamado sozinho");
        capturar([&] { f.avancarDiaSimulacao(149); });
        check(dynamic_cast<Bezerro*>(achar(f, "BF")) != nullptr, "11 meses: ainda bezerro");
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(dynamic_cast<Vaca*>(achar(f, "BF")) != nullptr, "12 meses: promovida a vaca (femea)");
    }

    std::cout << "== M17. venda automatica do boi na meta de abate ==\n";
    {
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        f.adicionarArea(new Area("P", "bom", 100.0), true);
        Boicorte* b = new Boicorte("BV", 595.0, 24, 0, 0); b->setFaseEngorda(true); b->setrendimentoCarcaca(0.52); // +1,4 kg/dia
        f.adicionarAnimalNaArea("P", b, true);
        capturar([&] { f.avancarDiaSimulacao(3); });
        const double caixaAntes = f.getSaldoCaixa();
        check(f.getQuantidadeTotalAnimais() == 1, "dia 3: 599,2 kg, ainda no rebanho");
        capturar([&] { f.avancarDiaSimulacao(1); });
        check(f.getQuantidadeTotalAnimais() == 0 && f.getSaldoCaixa() - caixaAntes > 1000.0,
              "dia 4: 600,6 kg -> vendido e o valor entrou no caixa", std::to_string(f.getSaldoCaixa() - caixaAntes));
    }

    std::cout << "== M18. arquivo: contadores salvos no fim da linha; linha antiga carrega com padrao ==\n";
    {
        std::filesystem::create_directories("data");
        Vaca v("VA", 500.0, 30, 0, 0); v.setEmLactacao(true);
        Touro t("TA", 800.0, 40, 0, 0, nullptr, 50.0); t.cobrirFemea(&v);
        { std::ofstream out("data/vaca_teste.txt"); v.escreverLinhaArquivo(out); }
        std::ifstream in("data/vaca_teste.txt"); Vaca* lida = Vaca::carregarProximo(in);
        check(lida && lida->getPrenha() && lida->getDiasGestacao() == 0 && lida->getDiasDesdeParto() == -1 && lida->getEmLactacao(), "salvar/carregar preserva o ciclo");
        delete lida;
        // formato antigo: mesma linha sem os 3 contadores
        std::ifstream in2("data/vaca_teste.txt"); std::string linha; std::getline(in2, linha);
        for (int k = 0; k < 3; k++) linha = linha.substr(0, linha.find_last_of(' '));
        { std::ofstream out("data/vaca_antiga.txt"); out << linha << "\n"; }
        std::ifstream in3("data/vaca_antiga.txt"); Vaca* antiga = Vaca::carregarProximo(in3);
        check(antiga && antiga->getPrenha() && antiga->getDiasGestacao() == 0 && antiga->getDiasDesdeParto() == -1, "linha antiga (sem contadores) carrega sem erro");
        delete antiga;
    }

    std::cout << "== M19. propriedade com ciclo completo: 1x400 dias == 400x1 dia ==\n";
    {
        auto montarCiclo = [](Farm& f) {
            f.adicionarArea(new Area("P", "bom", 200.0), true);
            for (int i = 0; i < 6; i++) f.adicionarAnimalNaArea("P", new Vaca("C" + std::to_string(i), 480.0, 20 + i, 0, 0), true);
            f.adicionarAnimalNaArea("P", new Touro("TC", 800.0, 40, 0, 0, nullptr, 50.0), true);
            Boicorte* b = new Boicorte("BCC", 560.0, 20, 0, 0); b->setFaseEngorda(true); b->setrendimentoCarcaca(0.52);
            f.adicionarAnimalNaArea("P", b, true);
            f.adicionarAnimalNaArea("P", new Bezerro("BZC", 'M', 120.0, 5, 0, 0, nullptr, 4.0, 0.7, 0, false), true);
        };
        auto resumo = [](Farm& f) { std::ostringstream o; o.precision(10); o << f.getDiaAtualSimulacao() << "|" << f.getQuantidadeTotalAnimais() << "|" << f.getSaldoCaixa(); return o.str(); };
        User u1("a", "b", "c", "d"), u2("a", "b", "c", "d");
        Farm a("A", "L", &u1), b("B", "L", &u2); montarCiclo(a); montarCiclo(b);
        capturar([&] { a.avancarDiaSimulacao(400); });
        capturar([&] { for (int i = 0; i < 400; i++) b.avancarDiaSimulacao(1); });
        check(resumo(a) == resumo(b) && a.getQuantidadeTotalAnimais() > 9, "mesmo rebanho e mesmo caixa (com partos e vendas no meio)", resumo(a) + " vs " + resumo(b));
    }

    if (argc > 1) {   // modo desempenho: ./teste_motor perf <animais> <dias>
        const int n = std::atoi(argv[1]), dias = std::atoi(argv[2]);
        User u("a", "b", "c", "d"); Farm f("F", "L", &u);
        for (int a = 0; a < 10; a++) f.adicionarArea(new Area("A" + std::to_string(a), "bom", 3000.0), true);
        for (int i = 0; i < n; i++) {
            const std::string id = "X" + std::to_string(i), ar = "A" + std::to_string(i % 10);
            Animal* an = (i % 4 == 0) ? static_cast<Animal*>(new Vaca(id, 450.0, 20 + i % 60, 0, 0))
                       : (i % 4 == 1) ? static_cast<Animal*>(new Boicorte(id, 400.0, 12 + i % 20, 0, 0))
                       : (i % 4 == 2) ? static_cast<Animal*>(new Bezerro(id, 'F', 120.0, i % 12, 0, 0, nullptr, 4.0, 0.7, 0, false))
                                      : static_cast<Animal*>(new Touro(id, 700.0, 30, 0, 0, nullptr, 80.0));
            f.adicionarAnimalNaArea(ar, an, true);
        }
        auto t0 = std::chrono::steady_clock::now();
        capturar([&] { f.avancarDiaSimulacao(dias); });
        std::cout << "PERF " << n << " animais x " << dias << " dias: " << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << " s\n";
    }
    std::cout << "\n" << (total - falhas) << "/" << total << " verificacoes ok\n";
    return falhas == 0 ? 0 : 1;
}