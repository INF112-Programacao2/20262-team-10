# 🐄 Sistema de Gestão - Fazenda Leiteira (FarmManager)

![C++](https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)
![UFV](https://img.shields.io/badge/UFV-INF_112-red?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-Entrega_Final-success?style=for-the-badge)

Projeto desenvolvido para a disciplina de **Programação Orientada a Objetos (INF 112)**, do curso de Ciência da Computação da **Universidade Federal de Viçosa (UFV)**.

O **FarmManager** é um sistema completo de gestão zootécnica, financeira, operacional e genealógica para propriedades rurais em **C++17** via terminal (CLI). Mais do que um cadastro de registros, o sistema aplica algoritmos de cálculo nutricional, penalização por superlotação de pastagens, projeção financeira (*Break-Even*), integração com APIs de cotação em tempo real, avaliação genética multi-geracional, simulação do tempo (Motor do Tempo) e apoio à decisão no manejo do rebanho.

---

## 🚀 Início rápido (para quem nunca viu o projeto)

Não é preciso saber nada de pecuária nem de C++: basta seguir os passos abaixo, na ordem.

### 1. Instale as ferramentas (uma vez só)

O programa roda no **terminal** e precisa de um compilador C++ (`g++` 9 ou mais novo, ou `clang` 9 ou mais novo), do `make` e do `git`. O `curl` é opcional (serve só para buscar cotações na internet).

| Sistema | Comando para instalar |
|---|---|
| **Ubuntu / Debian / Linux Mint** | `sudo apt update && sudo apt install -y build-essential git curl` |
| **Fedora** | `sudo dnf install -y gcc-c++ make git curl` |
| **macOS** | `xcode-select --install` (instala `clang`, `make` e `git`) |
| **Windows** | Use o **WSL** (um Ubuntu dentro do Windows): abra o *PowerShell como administrador*, rode `wsl --install`, reinicie o computador, abra o aplicativo **Ubuntu** e siga a linha do Ubuntu acima. Todos os comandos seguintes são digitados nesse terminal do Ubuntu. |

Para conferir se deu certo: `g++ --version` (ou `clang++ --version` no macOS) deve mostrar a versão, e `make --version` também.

### 2. Baixe o projeto

```bash
git clone https://github.com/INF112-Programacao2/20262-team-10.git
cd 20262-team-10
```

### 3. Compile e execute com um único comando

```bash
make run
```

Na primeira vez o `make` compila tudo (leva alguns segundos) e já abre o programa. Nas próximas vezes ele só recompila o que mudou.

### 4. Primeiro uso, passo a passo

No menu, você digita o **número da opção** e aperta **Enter**. Quando aparecer `Pressione ENTER para continuar...`, aperte **Enter**.

| Na tela aparece | Você digita |
|---|---|
| `[1] Cadastrar Primeiro Usuario` | `1`, depois um login (ex.: `joao`), uma senha, seu nome e um cargo (ex.: `Produtor`) |
| `---SISTEMA DE LOGIN---` | `1` (Fazer Login) e o login e a senha que você acabou de criar |
| `=== MINHAS FAZENDAS ===` | `3` (Criar nova fazenda), um nome (ex.: `Fazenda Boa Vista`) e uma cidade. A fazenda já abre em seguida |
| `=== PAINEL DE GESTAO ===` | `2` (Gerenciar Areas) → `2` (Criar Nova Area): nome `Pasto Sul`, estado `bom`, tamanho `10` |
| `=== GERENCIAR AREAS ===` | `3` (Selecionar Area Atual): `Pasto Sul`. Depois `0` para voltar ao painel |
| `=== PAINEL DE GESTAO ===` | `3` (Gerenciar Animais) → `1` (Adicionar): tipo `1` (vaca), peso `480`, idade `30`, vacinas `0`, valor de compra `0`, lactação `S`, leite `18`. Escolha `1` de novo e o tipo `2` (touro): peso `800`, idade `40`, vacinas `0`, valor `0`, dose `50`. Depois `0` |
| `=== PAINEL DE GESTAO ===` | `9` (Avancar Tempo) → `3` (meses) → `12` → `s` para confirmar |

Ao fim da simulação aparece o relatório do ano: caixa, ração consumida, **eventos do rebanho** (a vaca foi coberta pelo touro, pariu um bezerro e foi coberta de novo) e a linha do tempo. Use `1` (Relatórios) para ver os relatórios a qualquer momento e `0` para salvar e sair do painel; na tela de login, `3` encerra o programa. Tudo fica salvo na pasta `data/` e reaparece quando você abrir o programa de novo.

> Sem internet o programa funciona normalmente: ele só avisa que não conseguiu consultar o dólar e simula sem reajustar o preço da ração.

### 5. (Opcional) Ver uma simulação pronta, sem digitar nada

```bash
./bin/main --headless entrada.txt saida.txt
```

Isso executa os comandos de [`entrada.txt`](entrada.txt) (cria um usuário, uma fazenda com 4 animais e simula 30 dias) e grava o resultado em `saida.txt`. Veja a seção [Modo Headless](#-modo-headless-execução-sem-menu). O exemplo cria o usuário **`operador`** com a senha **`senha123`**: depois você pode entrar com ele no `make run` e abrir a `FazendaTeste`.

### Problemas comuns

| Mensagem | O que fazer |
|---|---|
| `make: command not found` ou `g++: command not found` | As ferramentas do passo 1 não foram instaladas. |
| Erro com `filesystem` ao compilar | O `g++` é antigo (anterior ao 9). Atualize o compilador. |
| Caracteres estranhos como `[2J[H` na tela | O terminal não entende o comando de limpar a tela (acontece no `cmd` antigo do Windows). Use o WSL ou o *Windows Terminal*. |
| Quero começar do zero | Apague a pasta `data/` (ela guarda usuários, fazendas e animais) e rode `make run` de novo. |
| Depois de um `git pull` o programa se comporta de forma estranha | Rode `make clean` e depois `make run` para recompilar tudo do zero. |

---

## 🧠 O que diferencia o FarmManager de um gerenciador de registros comum?

Um gerenciador de registros tradicional apenas armazena e consulta dados (CRUD). O **FarmManager** processa os dados do rebanho para responder perguntas práticas do produtor e automatizar decisões de manejo:

1. **Planejamento de Gastos e Estoque de Ração (`Area`, `Farm`, `Animal`):**
   * Calcula polimorficamente o consumo diário individual de cada animal conforme peso vivo, categoria (`vaca`, `touro`, `boicorte`, `bezerro`) e fase produtiva (lactação, engorda, desmame/recria).
   * Converte o consumo em **sacos de ração por dia** e projeta a demanda para **30 dias**, separada por tipo (`Ração Engorda`, `Ração Avulsa` e `Ração Recria`), além do custo diário em reais (`R$`).
2. **Controle de Lotação e Penalidade Financeira por Superlotação (`Area`):**
   * Calcula a capacidade máxima de cabeças/hectare conforme a qualidade do pasto (`seco` = 0,5; `ruim` = 1,0; `intermediario` = 2,0; `bom` = 3,0; `muito bom` = 4,0 — com normalização e validação de entrada) e exibe a taxa de ocupação percentual.
   * **Impacto real no custo com teto fisiológico:** quando uma área ultrapassa **100% da capacidade**, `Area::calcularFatorSuperlotacao()` aplica um **fator multiplicador proporcional (`lotação / 100.0`) limitado ao teto fisiológico de `2,0x`** sobre o consumo de sacos e sobre o gasto diário de ração dos animais daquela área, simulando o aumento de suplementação em pasto superlotado sem distorcer fisicamente a capacidade de ingestão.
3. **Análise Financeira e Ponto de Equilíbrio (*Break-Even*):**
   * Separa **dinheiro real** de **valorização do rebanho**: só a venda de leite entra no saldo de caixa no dia a dia; o ganho de peso de bois e bezerros (com ágio por sexo/idade e rendimento de carcaça) aparece à parte como *valorização do rebanho* e só vira dinheiro quando o animal é vendido — assim a mesma engorda nunca é contada duas vezes.
   * Cruza essa receita de caixa contra o gasto diário com alimentação e manejo. No relatório de *Break-Even* (`emitirRelatorioBreakEvenEVendas`), informa se o caixa já está positivo, **quantos dias faltam no ritmo atual para empatar o caixa**, ou alerta quando a operação diária está no prejuízo.
4. **Algoritmo de Score Genético em $O(N \log N)$ (`Farm::recalcularScoresGeneticos`):**
   * Modularizado em 4 etapas claras (`coletarAnimaisVivosOrdenados`, `atualizarAncestraisComVinculo`, `calcularAjusteDeDescendentes` e `aplicarScoresFinais`), ordena os arrays dinâmicos brutos de animais vivos e `SnapshotAncestral` com `std::sort` (`<algorithm>`) e realiza cruzamentos via **Busca Binária** (sem coleções da STL como `std::vector`), escalando com eficiência para milhares de animais.
   * Calcula o `scoreBase` (0 a 100) ponderando peso atual vs. peso esperado para a idade, ganho médio diário e indicador produtivo (leite na vaca — preservando a última produção conhecida `ultimaProducaoLeiteDia` durante o período seco sem gerar receita — e rendimento de carcaça no boi de corte).
   * Ajusta o `scoreGenetico` percorrendo recursivamente até **3 gerações de ancestrais** (com decaimento de peso `0,5` por geração), somando a contribuição de **todos os descendentes** ($\ge 6$ meses, inclusive já vendidos/removidos) em relação à média do rebanho e aplicando penalidade quando falta histórico genealógico.
   * Mantém a tabela compartilhada de ancestrais enxuta via coleta/limpeza recursiva (`limpezaDeAncestrais`), preservando apenas registros ligados a animais vivos na fazenda.
5. **Valoração de Mercado Proporcional ao Score e Rankings Personalizados (`Animal::calcularValorVendaSugerido`, `Farm`):**
   * Cada animal possui o atributo `valorVendaSugerido` e o método polimórfico `calcularValorVendaSugerido(precoArroba, precoLeite)`, que calcula o valor sugerido de venda com base no peso/arroba, produção leiteira/prenhez (vacas), rendimento/acabamento (bois de corte), ágio de idade/sexo (bezerros) ou banco de sêmen (touros), multiplicados pelo fator genético `Animal::getFatorPrecoGenetico()` (`0,85 + 0,003 × scoreGenetico`, gerando de `-12%` a `+15%` conforme o score).
   * O sistema oferece rankings de tamanho personalizado **Top N** ordenados com `std::sort` tanto por **Score Genético** (`listarTopAnimaisPorScore`) quanto por **Valor de Venda Sugerido** (`listarTopAnimaisPorValorVenda`).
6. **Apoio à Decisão Reprodutiva e de Maturidade:**
   * **Bloqueio de consanguinidade (`Vaca::emprenhar`):** impede coberturas entre parentes próximos (mesmo pai, mesma mãe ou relação pai/filha e mãe/filho) e valida idade mínima reprodutiva (15 meses) e status de quarentena.
   * **Recomendação automática na promoção (`Bezerro::recomendarDestinoMaturidade` & `Area::promoverAnimal`):** ao atingir 12 meses, fêmeas são direcionadas para `vaca` e machos são recomendados para `touro` (se `scoreGenetico >= 60`) ou `boicorte` (caso contrário). Durante a promoção, `Animal::copiarEstadoParaPromocao` preserva estado de saúde, temperamento, quarentena, `idPai`, `idMae`, filhos e dados de score genético na nova categoria.
7. **Motor do Tempo (`Farm::avancarDiaSimulacao`):**
   * Simula de 1 dia a 5 anos: caixa, consumo de ração (com o preço reajustado pela variação do dólar), crescimento e idade de cada animal (polimorfismo em `avancarUmDia`), desgaste do pasto por superlotação e carência sanitária.
   * Fecha o **ciclo do rebanho** sozinho: cobertura automática (respeitando o bloqueio de parentesco), gestação de 285 dias e parto, lactação e secagem, desmame aos 7 meses, promoção aos 12 meses e venda dos bois que atingem a meta de abate.
   * É determinístico (sem sorteios): simular 1 × 400 dias ou 400 × 1 dia dá exatamente o mesmo resultado, o que a suíte de testes verifica.

---

## 🧭 Fluxo Completo do Sistema e Funcionalidades (`main.cpp`)

Ao executar o sistema, o usuário percorre três níveis de navegação:

### 1. Módulo de Acesso e Usuários (`moduloLogin`)
* **Primeiro acesso:** caso não existam usuários cadastrados, o sistema guia o cadastro do primeiro usuário (login, senha, nome do proprietário e cargo).
* **Login e Cadastro:** permite autenticar usuários existentes ou criar novas contas. As senhas são armazenadas com hash (`User::gerarHash`), nunca em texto puro.
* **Isolamento por proprietário:** cada usuário possui suas próprias fazendas e suas próprias configurações de cotações e preços de ração.

### 2. Seleção de Propriedade (`menuMinhasFazendas`)
Após o login, o proprietário pode:
* Listar todas as suas fazendas cadastradas (exibindo nome, localização e dia atual).
* Abrir/carregar uma fazenda existente.
* Criar uma nova fazenda (já associada ao usuário logado e aberta em seguida).
* Fazer logout e retornar à tela de login.

### 3. Painel de Gestão da Fazenda
Com a fazenda aberta, o menu principal oferece:

* **`[1] Relatórios` (`menuRelatorios`):**
  * *Relatório Operacional:* total do rebanho por categoria, receita de caixa (leite), gasto, lucro de caixa e valorização do rebanho por dia, consumo diário e mensal (30 dias) de sacos de ração e alertas de manejo.
  * *Relatório de Caixa e Break-Even:* saldo em caixa, total acumulado em vendas, prejuízo acumulado em mortes, baixas registradas, lucro de caixa diário e estimativa de dias para atingir o ponto de equilíbrio.
  * *Ranking Top N Animais por Score Genético* e *por Valor de Venda* (posição, ID, tipo, área, peso, idade, filhos, score e valor sugerido em `R$`).
* **`[2] Gerenciar Áreas` (`menuGerenciarAreas`):**
  * Listar áreas/pastos (hectares, estado do pasto, lotação atual/máxima e contagem por tipo), criar área (o nome pode ter espaços, ex.: `Pasto Sul`), selecionar a área atual e listar seu rebanho, editar estado do pasto ou hectares (reformar o pasto zera o desgaste acumulado), consultar gasto e sacos de ração da área e remover áreas vazias.
* **`[3] Gerenciar Animais` (`menuGerenciarAnimais`):**
  * Adicionar `Vaca`, `Touro`, `Boicorte` ou `Bezerro` na área atual (IDs automáticos `VC`, `TR`, `BC`, `BZ`, validação de peso, idade, vacinas, valores e sexo `M`/`F`; valor de compra maior que zero é debitado do caixa).
  * Buscar animal por ID (ficha completa, área, filhos, gasto diário individual com fator de superlotação e valor de venda atualizado).
  * Atualizar fase produtiva (lactação e produção de leite, fase de engorda ou desmame).
  * Remover animal: **vendido** (credita o caixa e registra a baixa), **morto** (o custo investido vira prejuízo) ou removido/outro.
  * Consultar genealogia (árvore de ancestrais e lista de filhos, ativos ou históricos).
  * Emitir o **certificado zootécnico** do animal em `./certificados/certificado_<id>.txt`.
  * Aplicar medicamento (vacina, antibiótico, vermífugo...): respeita o intervalo entre doses, debita o custo do caixa e abre um período de **carência** em que o animal não pode ser vendido.
* **`[4] Movimentação e Reprodução` (`menuMovimentacaoReproducao`):**
  * Transferir um animal ou um lote de animais entre áreas.
  * Realizar cobertura (`Touro x Vaca`) com validação de parentesco e idade.
  * Registrar nascimento (cria o bezerro, vincula pai/mãe, faz o parto e atualiza scores genéticos).
  * Promover bezerros elegíveis ($\ge 12$ meses) com recomendação automática de destino.
  * Recalcular manualmente os scores genéticos de todo o rebanho.
* **`[5] Cotações e Rações` (`menuCotacoesRacoes`):**
  * Visualizar os valores atuais (dólar, litro do leite, arrobas do boi e da vaca, peso e preço das 3 sacas de ração).
  * **Atualização via APIs + manual:** busca o dólar (`economia.awesomeapi.com.br`) e as arrobas (`agrodocai.com.br/api/v1/cotacao`) via `curl` (limite de 5 s, para não travar sem internet) e pede em seguida leite e rações. O dólar salvo aqui é a **referência** dos preços de ração usada pelo Motor do Tempo.
  * **Edição individual** de qualquer um dos 10 parâmetros de mercado.
* **`[6] Importar Lote (.txt ou .csv)`:** importa áreas, animais e ancestrais de um arquivo (veja a próxima seção). Também funciona pela linha de comando: `./bin/main arquivo.txt` ou `./bin/main planilha.csv` (a importação acontece depois do login, ao abrir a fazenda).
* **`[7] Salvar Tudo Agora` / `[8] Trocar de Fazenda` / `[0] Salvar e Voltar ao Login`.**
* **`[9] Avançar Tempo (Simulação)`:** escolhe a unidade (dias, semanas, meses ou anos) e a quantidade (até 5 anos) e executa o **Motor do Tempo**. A cada dia simulado:
  * **Caixa:** entra só o dinheiro real (leite vendido, vendas de animais); o ganho de peso é somado à parte como valorização do rebanho. O preço da ração acompanha a variação do dólar em relação à cotação de referência (consultada na API, sem alterar a referência salva).
  * **Pasto:** área acima de 100% de lotação acumula desgaste e, com 60 pontos, cai um nível (a capacidade cai junto); abaixo de 100% o pasto descansa.
  * **Animais:** crescimento até o teto de peso da categoria, idade, ganho médio de peso e carência sanitária.
  * **Ciclo do rebanho:** vaca vazia e apta (15 meses ou mais, fora da quarentena, 60 dias após o parto) é coberta pelo primeiro touro elegível sem parentesco próximo; parto aos 285 dias de gestação (o bezerro nasce na área da mãe); a vaca seca aos 305 dias de lactação ou 60 dias antes do próximo parto; desmame aos 7 meses; promoção aos 12 meses; boi de corte que atinge a meta de abate (ou 600 kg) é vendido pelo valor sugerido.
  * Ao final, um relatório mostra financeiro, consumo de ração, efeito do dólar, eventos do rebanho, pastos e a linha do tempo.
* **`[10] Quarentena`:** criar a área de quarentena (nível de biossegurança de 1 a 3 e CRMV do veterinário), enviar um animal para isolamento por N dias (com motivo), listar os isolados e dar alta (o animal volta à área de origem). Animal em quarentena não gera receita, não é vendido e não reproduz.

---

## 📄 Guia de Entrada de Dados e Importação em Lote (`.txt` e `.csv`)

O sistema aceita dados por **quatro vias**:
1. **Menus interativos da CLI** (cadastro um a um pelo teclado).
2. **Arquivo de lote `.txt`**, pelo menu `[6]` ou pela linha de comando (`./bin/main caminho_do_arquivo.txt`).
3. **Planilha `.csv`** exportada do Excel/LibreOffice/Google Planilhas, pelos mesmos caminhos.
4. **Modo headless** (roteiro de comandos, ver a seção [Modo Headless](#-modo-headless-execução-sem-menu)).

A pasta `./data/` é gerenciada pelo próprio programa e **não** deve ser editada como arquivo de lote.

### Formato do lote `.txt`
`ParserPlanilha::importarLote()` lê linha a linha, ignorando linhas em branco e comentários iniciados por `#`. Os campos são separados por espaço; nomes com espaço usam `_` no lugar (`Pasto_Sul` vira a área `Pasto Sul`). Há **3 comandos**:

1. **`AREA`** — cria uma área/pasto (se ainda não existir na fazenda):
```text
AREA <nome_area> <estado_pasto> <hectares>
```
2. **`ANCESTRAL`** — registra parentes ou filhos históricos já vendidos/mortos (exatamente **8 campos**):
```text
ANCESTRAL <id> <sexo_M_F_ou__> <peso> <idade_meses> <status> <score_base> <idPai_ou__> <idMae_ou__>
```
3. **`ANIMAL`** — adiciona um animal vivo na área (com genealogia opcional ao final da linha):
```text
ANIMAL <area> vaca     <ID|AUTO> <peso> <idade_meses> <em_lactacao_0_ou_1> <litros_dia> [idPai idMae [snapPai_8_campos] [snapMae_8_campos]]
ANIMAL <area> touro    <ID|AUTO> <peso> <idade_meses> <valor_dose_semen>                 [idPai idMae [snapPai_8_campos] [snapMae_8_campos]]
ANIMAL <area> boicorte <ID|AUTO> <peso> <idade_meses> <em_engorda_0_ou_1> <rendimento>   [idPai idMae [snapPai_8_campos] [snapMae_8_campos]]
ANIMAL <area> bezerro  <ID|AUTO> <sexo_M_ou_F> <peso> <idade_meses> <desmamado_0_ou_1>  [idPai idMae [snapPai_8_campos] [snapMae_8_campos]]
```

### Exemplo prático comentado
```text
# area de 80 ha com pasto muito bom
AREA Pasto1 muito_bom 80.0
# avo paterno ja vendido
ANCESTRAL TR00 M 920.00 84 vendido 86.00 _ _

ANIMAL Pasto1 touro TR1 880.00 48 150.00 TR00 _
ANIMAL Pasto1 vaca VC1 560.00 42 1 26.50
ANIMAL Pasto1 bezerro AUTO M 185.00 8 1 TR1 VC1
```

### Importando uma planilha `.csv`
A planilha segue **as mesmas colunas, na mesma ordem** do `.txt` (uma linha por registro, primeira coluna = `AREA`, `ANCESTRAL` ou `ANIMAL`). A conversão é feita na memória, sem gravar nenhum arquivo extra:
* Separador `,` `;` ou TAB (detectado sozinho); a extensão pode ser `.csv`, `.CSV` etc.
* Uma linha de cabeçalho começando com `comando` é ignorada.
* Nomes com espaço podem ser escritos normalmente (`Pasto Sul`).
* Números no formato brasileiro funcionam quando o separador não é a vírgula: `450,5` e `1.200,50` viram `450.5` e `1200.5`.
* Colunas opcionais vazias valem 0 (ex.: litros de uma vaca seca, ou `em_lactacao`/`em_engorda`/`desmamado` em branco).

```text
comando;area;tipo;id;peso;idade;campo1;campo2
AREA;Pasto Sul;bom;10
ANIMAL;Pasto Sul;vaca;AUTO;480;30;0;
ANIMAL;Pasto Sul;vaca;AUTO;450,5;40;1;18,5
ANIMAL;Pasto Sul;touro;AUTO;850;40;1.200,00
```

### Regras importantes sobre IDs, pais e filhos na importação
* **`AUTO` vs. ID explícito:** `AUTO` gera o próximo ID (`VC`, `TR`, `BC`, `BZ`). Quando outros animais da mesma importação precisarem referenciar aquele animal como `idPai` ou `idMae`, use **ID explícito** (ex.: `TR1`, `VC1`) e evite `_` dentro de IDs.
* **Vinculação automática de filhos:** não é preciso listar filhos na linha dos pais — ao informar `idPai` e `idMae` nos filhos (vivos ou históricos), `Farm::sincronizarFilhosNosPais()` preenche os filhos de todos os pais vivos (mesmo que os filhos apareçam antes dos pais no arquivo).
* **Importar o mesmo arquivo duas vezes:** áreas que já existem são reaproveitadas; animais com ID explícito repetido geram erro (use `AUTO` se quiser adicionar mais animais).
* **Validação em massa (teste de stress):** o importador foi validado com um lote de **10 áreas** (incluindo superlotadas), **~20.000 animais vivos** e **~1.980 registros `ANCESTRAL`**, cobrindo **4 a 5 gerações**.

---

## 💾 Persistência de Dados

Todos os dados são salvos localmente em `./data/` (criada automaticamente na primeira execução), em arquivos `.txt`, sem banco de dados externo:

* `usuarios.txt` — credenciais (hash da senha), perfil, cotações e preços/pesos de ração por usuário.
* `fazendas.txt` — fazendas, saldo de caixa, acumulados financeiros, dia da simulação e próximo ID.
* `areas.txt` — áreas/pastos de cada fazenda.
* `vacas.txt`, `touros.txt`, `boicortes.txt`, `bezerros.txt` — dados de cada categoria (a vaca guarda também a última produção de leite e os contadores do ciclo reprodutivo, com leitura compatível com arquivos antigos).
* `ancestrais.txt` — tabela compartilhada de `SnapshotAncestral` para genealogia e score mesmo após venda/morte de parentes.
* `financeiro.txt` — baixas (vendas e mortes) e gasto com medicamentos.
* `quarentena.txt` — configuração e fichas da área de quarentena.
* `desgaste_pasto.txt` — desgaste acumulado de cada pasto (Motor do Tempo).
* `cotacao.txt`, `cotacao_boi.txt` — última resposta das APIs (arquivos temporários).

**Como funciona o salvamento:**
* Alterações nos menus marcam a sessão para **salvamento automático** ao voltar ao painel; importações, simulações, cotações, troca de fazenda e logout também salvam.
* `Farm::salvarFazenda()` reescreve cada arquivo de espécie **uma única vez** (`salvarAnimaisPorTipoEmLote`), preservando dados de outras fazendas e usuários.
* Ao remover, vender ou promover animais, o registro é retirado do arquivo da categoria anterior (sem registros órfãos).
* A gravação usa arquivos temporários (`*_temp.txt` / `*.tmp`) antes de substituir o arquivo final, evitando corrupção em caso de falha.

---

## 🏛️ Arquitetura, Estrutura do Projeto e Status dos Módulos

O projeto foi construído sob restrições acadêmicas de POO em C++17 com foco no domínio de ponteiros e memória:

* **Sem coleções da STL (`std::vector`, `std::list`, `std::map`):** toda agregação usa **arrays dinâmicos manuais** (`Animal**`, `Area**`, `SnapshotAncestral*`, `std::string*`, `SacaRacao**`, `RegistroSanitario**`) com realocação e liberação nos destrutores. Da biblioteca padrão são usados apenas algoritmos (`std::sort`, `std::binary_search`) e `std::unique_ptr` para vetores temporários.
* **Polimorfismo:** classe abstrata `Animal` com métodos virtuais puros especializados em `Vaca`, `Touro`, `Bezerro` e `Boicorte` (gasto, receita, consumo, valor de venda e `avancarUmDia`); `AreaQuarentena` especializa `Area`.
* **Tratamento de exceções:** entradas inválidas lançam `std::invalid_argument` / `std::runtime_error`, tratadas nos menus sem derrubar o programa.
* **Documentação Doxygen:** todos os headers (`include/*.hpp`) estão comentados no padrão `/** @brief @param @return */`; `make docs` gera o HTML (veja abaixo).

### Estrutura do Repositório
```text
.
├── include/            # Cabeçalhos (.hpp) documentados em Doxygen
├── src/                # Implementações (.cpp) e ponto de entrada (main.cpp)
├── testes/             # Suíte de testes do Motor do Tempo (motorTempo.cpp)
├── docs/               # Diagrama UML de classes (PDF e PNG); docs/doxygen é gerado por "make docs"
├── data/               # Persistência local (.txt) — criada ao executar
├── build/, bin/        # Objetos e executável — criados ao compilar
├── entrada.txt         # Roteiro de exemplo do modo headless
├── saida.txt           # Saída gerada a partir de entrada.txt
├── Doxyfile            # Configuração do Doxygen
└── Makefile            # Compilação, execução, testes e documentação
```

### Status Final dos Módulos
| Módulo | Classes / arquivos | Status |
|---|---|---|
| Usuários e cotações | `User`, `SacaRacao` | ✅ Integrado (login, hash de senha, APIs com limite de tempo) |
| Fazenda, áreas e rebanho | `Farm`, `Area`, `Animal`, `Vaca`, `Touro`, `Boicorte`, `Bezerro` | ✅ Integrado |
| Genealogia e score genético | `SnapshotAncestral`, `Farm::recalcularScoresGeneticos` | ✅ Integrado |
| Financeiro e baixas | `RegistroBaixa`, relatórios de caixa e Break-Even | ✅ Integrado (caixa só com dinheiro real) |
| Sanidade | `Medicamento`, `RegistroSanitario`, `HistoricoSanitario` | ✅ Integrado (menu `[3]` → `[7]`, carência bloqueia venda) |
| Quarentena | `AreaQuarentena` | ✅ Integrado (menu `[10]`) |
| Certificado zootécnico | `GerenciadorCertificado` | ✅ Integrado (menu `[3]` → `[6]` e comando `CERTIFICADO`) |
| Importação em lote | `ParserPlanilha` (`.txt` e `.csv`) | ✅ Integrado (menu `[6]`, linha de comando e headless) |
| Motor do Tempo | `Farm::avancarDiaSimulacao` | ✅ Integrado (menu `[9]` e comando `SIMULAR`), com ciclo reprodutivo, desmame, promoção e venda automáticos |
| Modo headless | `main.cpp` (`--headless`) | ✅ Integrado |
| Testes automatizados | `testes/motorTempo.cpp` | ✅ 82 verificações (`make teste`) |

---

## 👥 Equipe e Divisão de Responsabilidades

* **Paulo Vitor**
  * Estrutura geral do projeto e `Makefile`.
  * Implementação de `Farm`, `Area`, `User` (cotações/API e `sacaRacao.hpp`), trânsito/adição/remoção de animais e integração entre `Farm`, `Area` e `User`.
  * Leitura e escrita de arquivos (`Farm`, `Area` e subclasses de `Animal`), refatoração do `SnapshotAncestral` (`ancestrais.txt`), testes de carga em massa e correção de bugs e vazamentos de memória.
  * Participação na lógica do score genético, na importação em lote e em ajustes na `main.cpp`.

* **Vitor**
  * Implementação da classe base `Animal` e suas subclasses (`Vaca`, `Touro`, `Bezerro`, `Boicorte`), seus métodos e persistência circular dos dados.
  * Desenvolvimento de ~90% da interface CLI (`main.cpp`).
  * Participação na lógica do score genético e na importação em lote.

* **Marco Tulio**
  * Implementação base do `SnapshotAncestral` e participação na lógica do score genético.
  * Evolução final do relatório de *Break-Even*, integração dos gastos sanitários ao cálculo de gastos da `main` e módulo de certificado (`certificado.hpp`/`certificado.cpp`).
  * Implementação do modo headless. 

* **Elioenai**
  * Motor do tempo e parser de planilhas Excel/CSV (`parserplanilha.hpp`/`parser.cpp`) para conversão em dados legíveis pelo sistema.

* **Rhuan**
  * Módulo sanitário completo, controle de quarentena, saúde animal e registro de baixas (`Medicamento`, `RegistroSanitario`, `HistoricoSanitario`, `AreaQuarentena`, `RegistroBaixa`).

* **Equipe (Geral)**
  * Modelagem UML (`docs/Diagrama_Classes_FarmManager.pdf`).

---

## 💻 Diagrama Arquitetural de Classes

<div align="center">
  <a href="docs/Diagrama_Classes_FarmManager.pdf" target="_blank">
    <img src="docs/diagrama_preview.png" alt="Diagrama de Classes Mestre (PDF)" width="850">
  </a>
  <br>
  <p>
    <i>Clique na miniatura acima para abrir a modelagem UML, ou <a href="docs/Diagrama_Classes_FarmManager.pdf">baixe o arquivo PDF aqui</a>.</i>
  </p>
</div>

---

## 🛠️ Compilar, Executar, Testar e Documentar (referência)

Pré-requisitos e instalação: veja o [Início rápido](#-início-rápido-para-quem-nunca-viu-o-projeto). Todos os comandos são executados na pasta raiz do projeto.

| Comando | O que faz |
|---|---|
| `make run` | Compila o que for preciso (cria `build/` e `bin/` sozinho) e executa o programa |
| `make` | Só compila (gera `./bin/main`) |
| `./bin/main` | Executa o programa já compilado |
| `./bin/main arquivo.txt` ou `./bin/main planilha.csv` | Executa e importa o lote ao abrir a fazenda |
| `./bin/main --headless entrada.txt saida.txt` | Executa um roteiro sem menu (ver abaixo) |
| `make teste` | Compila e roda a suíte do Motor do Tempo (82 verificações) numa pasta separada (`build/teste_dados`), sem tocar nos seus dados |
| `make docs` | Gera a documentação Doxygen em `docs/doxygen/html/index.html` (precisa do Doxygen: `sudo apt install doxygen`) |
| `make clean` | Apaga `build/` e `bin/` para uma recompilação do zero |

O `Makefile` registra de quais headers cada `.cpp` depende: ao alterar um `.hpp`, o próximo `make` recompila tudo o que o inclui.

---

## 🤖 Modo Headless (execução sem menu)

Executa um roteiro de comandos sem login nem menu interativo — útil para demonstrações, testes e simulações longas:

```bash
./bin/main --headless entrada.txt saida.txt
```

O arquivo de entrada tem **um comando por linha**; linhas vazias e iniciadas por `#` são ignoradas. Os relatórios e mensagens vão para o arquivo de saída. Os dados são gravados em `data/` da pasta onde o comando é executado, como na CLI normal — para não misturar com dados reais, rode numa cópia da pasta do projeto.

### Comandos

| Comando | Efeito |
|---|---|
| `USUARIO <login> <senha> <nome_sem_espacos> <perfil>` | Cria o usuário (ou entra, se já existir com essa senha) |
| `LOGIN <login> <senha>` | Entra com um usuário existente |
| `FAZENDA <nome> [localizacao]` | Abre a fazenda do usuário; se não existir, cria (com a localização) |
| `AREA ...`, `ANIMAL ...`, `ANCESTRAL ...` | Mesmo formato do lote `.txt` (seção de importação) |
| `TRANSFERIR <id_animal> <area_destino>` | Move o animal de área |
| `COMPRAR <area> <tipo> <AUTO\|id> <valor> <campos_do_tipo...>` | Cria o animal e debita o valor do caixa |
| `VENDER <id_animal> [preco]` | Vende (sem preço = valor sugerido) |
| `MORTE <id_animal>` | Registra a morte |
| `COBERTURA <id_touro> <id_vaca>` | Cobertura manual |
| `NASCIMENTO <id_vaca> <area> <M\|F> <peso>` | Registra o nascimento |
| `PROMOVER` | Promove os bezerros aptos sem pedir confirmação |
| `CERTIFICADO <id_animal>` | Gera o certificado em `./certificados/` |
| `SIMULAR <dias>` | Executa o Motor do Tempo (1 a 1825 dias) |
| `RELATORIOS` | Relatório operacional, Break-Even e rankings Top 10 |
| `FIM` | Encerra (se `RELATORIOS` não foi chamado, os relatórios saem automaticamente) |

Se uma linha der erro, a execução para e o arquivo de saída mostra `[ERRO] Linha N: <motivo>`; o programa termina com código 1.

### Exemplo de entrada ([`entrada.txt`](entrada.txt))

```text
# Exemplo do modo headless (veja a secao "Modo Headless" do README)
# Cria um usuario para o processamento em lote (login, senha, nome, perfil)
USUARIO operador senha123 Fazendeiro administrador
FAZENDA FazendaTeste Vicosa
AREA Pasto1 bom 10
ANIMAL Pasto1 touro AUTO 800 40 50
ANIMAL Pasto1 vaca AUTO 500 36 1 12.5
ANIMAL Pasto1 boicorte AUTO 420 24 1 0.55
ANIMAL Pasto1 bezerro AUTO F 150 6 0
SIMULAR 30
RELATORIOS
FIM
```

### Trecho da saída ([`saida.txt`](saida.txt))

```text
=== EXECUCAO HEADLESS ===
Arquivo de entrada: entrada.txt

[OK] Usuario criado para execucao: Fazendeiro
[OK] Fazenda criada: FazendaTeste
Recalculando scores geneticos... Concluido!
...
Consultando a cotacao do dolar na API...
Dolar hoje: R$ 5.6872

=================== AVANCO DE TEMPO CONCLUIDO ===================
Periodo simulado: dia 0 -> dia 30 (30 dias)

--- FINANCEIRO ---
Receita do periodo (leite): R$ 1080.00
Gasto do periodo:           R$ 2942.62
Resultado de caixa:         R$ -1862.62
Valorizacao do rebanho (ganho de peso, vira dinheiro so na venda): R$ 850.25
Caixa: R$ 0.00 -> R$ -1862.62
Resultado diario no ultimo dia: R$ -63.93/dia
ALERTA: caixa negativo e operacao diaria sem lucro. Revise o rebanho e a lotacao.

--- CONSUMO DE RACAO NO PERIODO ---
Sacas de Racao Engorda: 8.59
Sacas de Racao Avulsa:  22.50
Sacas de Racao Recria:  0.00
Custo total de racao:   R$ 2552.02

--- DOLAR ---
Cotacao de referencia (cadastro): R$ 5.6872
Cotacao atualizada (API):         R$ 5.6872 (+0.00%)
Preco da racao reajustado em 0.00% (participacao do dolar: 100.00%)
Efeito do dolar na racao no periodo: R$ 0.00 (custo sem reajuste: R$ 2552.02)
Caixa final em US$: -327.51 | Resultado do periodo em US$: -327.51

--- EVENTOS DO REBANHO ---
Partos: 0 | Coberturas: 1 | Desmames: 1 | Promocoes: 0
Bois vendidos na meta de abate: 0 (R$ 0.00, ja somados ao caixa)

--- REBANHO ---
Animais: 4 -> 4
Peso medio: 467.50 kg -> 483.25 kg
Idade media: 26.50 -> 27.50 meses
...
[SUCESSO] Execucao headless concluida. Dia atual: 30
```

Em 30 dias a vaca foi coberta pelo touro e a bezerra foi desmamada sozinha. O caixa ficou negativo porque, nesse período, só o leite virou dinheiro; o ganho de peso aparece como valorização do rebanho. Com internet, a simulação consulta o dólar e a seção `--- DOLAR ---` mostra a cotação e o efeito no custo da ração. Neste exemplo a variação é 0% porque o usuário `operador` acabou de ser criado: a primeira cotação da conta vira a referência dos preços de ração; nas simulações seguintes, a referência fica fixa e a variação do dólar reajusta a ração. Sem internet, a seção mostra `Cotacao do dolar indisponivel` e a simulação roda sem reajuste da ração.

---

*Documentação atualizada conforme o código-fonte do repositório — INF 112, Universidade Federal de Viçosa (UFV).*
