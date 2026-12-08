# Contribuição da Pessoa 1 — Relatório (Grupo 2: Comunicação Entre Processos)

**Autoria:** Pedro Cardoso da Mata (Pessoa 1)

> **Escopo entregue pela Pessoa 1:**
> - Código base em C: `src/common.h`, `src/main.c`, `src/seq.c`, `src/metricas.c`, `Makefile`
> - Relatório: **Seção 1 (Arquitetura — Base e Versão Sequencial + linhas de código)** e **Questões 2 e 6**

---

## Seção 1 — Arquitetura (Base Comum e Versão Sequencial)

### 1.1 Visão Geral e Modularização

O executável `./pipeline` foi estruturado de forma modular para garantir que todas as três versões comparadas nos experimentos (`seq`, `pipe` e `shm`) executem **exatamente a mesma lógica de processamento** nas etapas P1 (leitor), P2 (filtro) e P3 (contador), isolando como única variável de comparação o mecanismo de comunicação e paralelização entre processos.

A arquitetura base é composta por quatro módulos principais:

1. **Interface e contratos compartilhados (`src/common.h`):** define a estrutura `msg_t` (48 bytes em arquitetura x86_64) trafegada entre os estágios, as configurações de linha de comando (`config_t`), o estado da etapa contadora (`p3_estado_t`), as estruturas de métricas (`metricas_filho_t`, `metricas_execucao_t`) e os protótipos das funções de P1, P2, P3 e dos três modos de execução (`executar_seq`, `executar_pipe`, `executar_shm`).
2. **Entrada e despacho via CLI (`src/main.c`):** processa os argumentos de linha de comando (`<entrada.csv> --versao seq|pipe|shm [--capacidade C] [--atraso-us U]` e opções auxiliares `--experimento`, `--repeticao`, `--metricas` e `--sem-metricas`), valida tipos e limites sem necessidade de recompilação entre experimentos e despacha a execução para a versão escolhida.
3. **Lógica das etapas P1/P2/P3 e versão sequencial (`src/seq.c`):** implementa a leitura e parsing do CSV (P1), a filtragem de códigos HTTP `>= 400` (P2), a contabilização por status com cálculo da média de tempo de resposta e aplicação opcional de `usleep(U)` (P3), além da versão sequencial (`--versao seq`) que encadeia essas funções em um único processo.
4. **Módulo de métricas (`src/metricas.c`):** encapsula a cronometragem monotônica via `clock_gettime(CLOCK_MONOTONIC)`, a gravação/leitura de métricas parciais de cada processo filho em arquivos temporários (`/tmp/pipeline_metricas_<pid>_p<etapa>.tmp`) e a consolidação automática de cada execução como nova linha em `resultados/metricas.csv`.

### 1.2 Protocolo de Mensagens (`msg_t`) e Encerramento

Todas as versões adotam a mesma mensagem fixa definida em `src/common.h`:

- **Registros de dados (`tipo = 0`):** preenchidos por P1 a cada linha do CSV com `id`, `servico[16]`, `status` e `tempo_ms`. P2 encaminha a P3 somente registros com `status >= 400`, incrementando seu contador local `sem_erro` para os demais.
- **Mensagem de término (`tipo = 1`):** ao atingir o fim do arquivo (`EOF`), P1 cria uma mensagem sentinela com o campo `lidos` preenchido (`p1_criar_msg_fim`). Ao recebê-la, P2 preenche `sem_erro` (`p2_completar_msg_fim`) e a repassa a P3, que consolida os totais (`p3_processar_fim`) e imprime o relatório padronizado (`p3_imprimir_resultado`).

### 1.3 Diagrama da Arquitetura Base e da Versão Sequencial (`--versao seq`)

Na versão sequencial, não há criação de processos filhos (`fork()`), buffers compartilhados ou canais IPC: um único processo no container executa o laço principal chamando diretamente as funções de P1, P2 e P3 sobre a mesma variável `msg_t` em memória local.

```mermaid
flowchart LR
    CLI["CLI (src/main.c)\nparse_args() -> config_t"] --> SEQ["Processo Único (--versao seq)\nexecutar_seq() (src/seq.c)"]
    CSV[("entrada.csv")] --> P1["P1 - Leitor\np1_abrir_csv()\np1_ler_proximo_registro()\np1_criar_msg_fim()"]
    SEQ --> P1
    P1 -->|"msg_t em pilha local\n(sem IPC)"| P2["P2 - Filtro\np2_eh_erro() (status >= 400)\np2_completar_msg_fim()"]
    P2 -->|"somente erros +\nmsg de fim"| P3["P3 - Contador\np3_processar_registro()\n[usleep(U) se --atraso-us]\np3_imprimir_resultado()"]
    P3 --> STDOUT[("stdout\nResumo consolidado")]
    SEQ -->|"CLOCK_MONOTONIC\n(tem_ipc = 0)"| MET["Módulo de Métricas\n(src/metricas.c)\nmetricas_registrar_csv()"]
    MET --> MCSV[("resultados/metricas.csv\n(campos IPC vazios)")]
```

### 1.4 Mapeamento Exato de Arquivos e Linhas de Código (Parte da Pessoa 1)

| Mecanismo / Componente | Arquivo | Linhas | Descrição |
| --- | --- | --- | --- |
| Definição da struct `msg_t` e constantes | `src/common.h` | 16–38 | Estrutura de 48 bytes trafegada entre P1, P2 e P3 (`tipo`, `id`, `servico[16]`, `status`, `tempo_ms`, `lidos`, `sem_erro`). |
| Estruturas de configuração, estado P3 e métricas | `src/common.h` | 43–95 | `versao_t`, `config_t`, `p3_estado_t`, `metricas_filho_t` e `metricas_execucao_t`. |
| Contratos compartilhados das etapas e versões | `src/common.h` | 103–139 | Protótipos reutilizados por `seq`, `pipe` e `shm`. |
| Parser da CLI e validação de parâmetros | `src/main.c` | 47–165 | `parse_u64()` e `parse_args()`: interpreta `<entrada.csv>`, `--versao`, `--capacidade`, `--atraso-us`, `--experimento`, `--repeticao`, `--metricas` e `--sem-metricas`. |
| Despacho para a versão selecionada | `src/main.c` | 167–189 | `main()`: seleciona `executar_seq()`, `executar_pipe()` ou `executar_shm()`. |
| Etapa P1 — abertura e leitura do CSV | `src/seq.c` | 17–128 | `p1_abrir_csv()` (com buffer de 64 KiB e descarte de cabeçalho), `p1_ler_proximo_registro()` e `p1_criar_msg_fim()`. |
| Etapa P2 — filtragem de erros HTTP | `src/seq.c` | 134–140 | `p2_eh_erro()` (`status >= 400`) e `p2_completar_msg_fim()`. |
| Etapa P3 — contabilização, atraso e saída | `src/seq.c` | 146–188 | `p3_inicializar()`, `p3_processar_registro()` (inclui `usleep(atraso_us)`), `p3_processar_fim()` e `p3_imprimir_resultado()` (status em ordem crescente e tratamento de 0 erros). |
| Execução sequencial (`--versao seq`) | `src/seq.c` | 195–247 | `executar_seq()`: encadeia P1 -> P2 -> P3 em processo único, mede `tempo_total_s` com `CLOCK_MONOTONIC` e grava em `resultados/metricas.csv` com `tem_ipc = 0`. |
| Cronometragem com `CLOCK_MONOTONIC` | `src/metricas.c` | 16–28 | `tempo_agora()` (`clock_gettime(CLOCK_MONOTONIC, ...)`) e `tempo_decorrido_s()`. |
| Persistência de métricas dos filhos via arquivo temporário | `src/metricas.c` | 39–99 | `metricas_caminho_temp()`, `metricas_salvar_filho()` e `metricas_carregar_filho()` (usadas pelos processos filhos P1/P2/P3 nas versões `pipe` e `shm`). |
| Gravação automática em `resultados/metricas.csv` | `src/metricas.c` | 101–216 | `garantir_diretorio_pai()` e `metricas_registrar_csv()`: cria diretório/cabeçalho automaticamente e grava campos IPC vazios na versão `seq`. |
| Compilação com flags exigidas | `Makefile` | 1–25 | Compila com `gcc -O2 -Wall -Wextra` e linka com `-pthread -lrt`, integrando automaticamente `src/pipe_ipc.c` e `src/shm_ipc.c`. |

---

## Seção 5 — Respostas às Questões (Questões 2 e 6)

### Questão 2 — Por que uma variável global comum não funciona para trocar dados entre processos criados via `fork()`?

No Linux, cada processo possui um **espaço de endereçamento virtual isolado**, controlado por sua própria tabela de páginas no kernel (`mm_struct`). Quando um processo chama `fork()`, o kernel cria um processo filho com uma cópia lógica do espaço de endereçamento do pai — incluindo o segmento de dados onde residem as variáveis globais (`.data` e `.bss`).

Por eficiência, o Linux implementa esse isolamento usando **Copy-on-Write (COW)**: imediatamente após o `fork()`, as páginas virtuais de pai e filho apontam para os mesmos quadros de memória física, mas marcadas como **somente leitura** nas tabelas de páginas. Assim que qualquer um dos processos tenta modificar uma variável global comum:

1. A MMU gera uma exceção de proteção (*page fault*) interceptada pelo kernel.
2. O kernel aloca um novo quadro de memória física, copia o conteúdo original da página e atualiza apenas a tabela de páginas do processo escritor com permissão de escrita.
3. A escrita ocorre exclusivamente nessa cópia privada; o outro processo continua enxergando o valor antigo em sua própria página física.

Consequentemente, uma variável global comum nunca propaga atualizações entre P1, P2 e P3 após o `fork()`. No projeto, isso explica diretamente a diferença arquitetural entre as versões:

- Na **versão sequencial** (`src/seq.c`, linhas 195–247), todas as etapas executam no mesmo processo, podendo operar diretamente sobre as variáveis locais `msg`, `estado`, `lidos` e `sem_erro` na mesma memória virtual.
- Nas **versões paralelas** (`--versao pipe` e `--versao shm`), como P1, P2 e P3 são processos separados criados via `fork()`, torna-se obrigatório recorrer a mecanismos explícitos de IPC fornecidos pelo sistema operacional — canais mediados pelo kernel (`pipe()`) ou mapeamentos marcados explicitamente como compartilhados (`mmap(..., MAP_SHARED, ...)` / `shm_open()`), nos quais o kernel mapeia os mesmos quadros físicos nas tabelas de páginas dos processos sem aplicar Copy-on-Write. Pelo mesmo motivo, para que o processo pai consolide as estatísticas de cada filho em `resultados/metricas.csv`, cada processo filho precisa persistir suas métricas parciais em arquivo temporário (`metricas_salvar_filho` / `metricas_carregar_filho`, em `src/metricas.c`, linhas 48–99).

---

### Questão 6 — A memória compartilhada superou o pipe em todos os cenários? Como a versão sequencial se saiu em relação às duas versões paralelas?

> **Origem dos valores:** `resultados/estatisticas.csv`, com média ± desvio padrão amostral de 5 repetições por configuração (container Docker com `--cpus=2`, máquina descrita na Seção 2).

#### Resumo comparativo dos tempos e vazões (Experimentos A–D e F)

| Experimento | Carga / Parâmetros | `seq` — Tempo (s) / Vazão (reg/s) | `pipe` — Tempo (s) / Vazão (reg/s) | `shm` (C=100) — Tempo (s) / Vazão (reg/s) |
| --- | --- | --- | --- | --- |
| **A** | 1.000 reg, 20% erros, atraso 0 | 0,0055 ± 0,0004 s / 184.109 ± 12.769 | 0,0068 ± 0,0008 s / 148.728 ± 16.850 | 0,0086 ± 0,0019 s / 119.755 ± 20.397 |
| **B** | 100.000 reg, 20% erros, atraso 0 | 0,188 ± 0,015 s / 535.014 ± 39.164 | 0,181 ± 0,020 s / 559.229 ± 59.150 | 0,232 ± 0,051 s / 448.239 ± 96.669 |
| **C** | 1.000.000 reg, 20% erros, atraso 0 | 1,632 ± 0,117 s / 615.189 ± 44.699 | 1,835 ± 0,243 s / 551.652 ± 62.798 | 2,237 ± 0,192 s / 449.795 ± 40.444 |
| **D** | 1.000.000 reg, 80% erros, atraso 0 | 1,709 ± 0,127 s / 587.706 ± 40.946 | 1,669 ± 0,049 s / 599.725 ± 17.858 | 2,172 ± 0,061 s / 460.742 ± 12.942 |
| **F** | 10.000 reg, 100% erros, atraso 1.000 µs | *(não aplicável)* | 11,63 ± 0,08 s / 859,8 ± 5,7 | 11,70 ± 0,15 s / 855,1 ± 11,0 |

#### Análise: Memória Compartilhada (`shm`) vs. Pipe (`pipe`)

**Não.** Nos dados medidos, a memória compartilhada não superou o pipe em nenhum cenário: ficou atrás em A–D e empatou no F. A razão depende de qual componente domina o tempo total de execução:

1. **Cenários de baixa carga (Experimento A — 1.000 registros):** o volume total transferido é muito pequeno (apenas 1.000 mensagens de 48 bytes de P1→P2, ~48 KiB, cabendo integralmente no buffer padrão de 64 KiB do pipe). O tempo total fica dominado pelo custo fixo de inicialização (`fork()`, criação/mapeamento da memória compartilhada, `sem_init()` e `waitpid()`), de modo que `pipe` e `shm` apresentam tempos muito próximos (0,0068 ± 0,0008 s no pipe contra 0,0086 ± 0,0019 s na shm; a diferença, de 1,8 ms, é da ordem do desvio padrão da shm).
2. **Cenários de alto volume sem atraso (Experimentos B, C e D — 100.000 e 1.000.000 registros):** com `pipe`, cada mensagem de `sizeof(msg_t) = 48` bytes exige chamadas de sistema `write()` e `read()`, provocando transições usuário↔kernel e duas cópias de dados por salto (espaço de usuário → buffer do kernel → espaço de usuário). Na `shm`, a cópia ocorre diretamente em espaço de usuário sobre o buffer circular mapeado, sem passar pelo kernel para mover dados; porém, o custo de sincronização por mensagem (`sem_wait()`/`sem_post()` em cada inserção/remoção) também impacta o tempo quando há contenção ou granularidade unitária. Além disso, no **Experimento D (80% de erros)**, o canal P2→P3 trafega quatro vezes mais mensagens do que no Experimento C (20% de erros), ampliando a diferença entre os custos de comunicação dos dois mecanismos. Nas medições, o pipe venceu nos três cenários: B 0,181 s contra 0,232 s, C 1,835 s contra 2,237 s e D 1,669 s contra 2,172 s (pipe contra shm). A vantagem do pipe cresceu de 0,40 s (C) para 0,50 s (D). O custo de sincronização da shm pesou mais que a economia de syscalls: com C=100, P1 passou 0,81 s bloqueado na escrita no Experimento C, contra 0,38 s no pipe, cujo buffer de 64 KiB comporta cerca de 1.365 mensagens.
3. **Cenário com consumidor lento (Experimento F — 10.000 registros, 100% erros, `--atraso-us 1000`):** P3 executa `usleep(1000)` para cada um dos 10.000 registros recebidos (`src/seq.c`, linhas 158–160), o que impõe um piso teórico mínimo de **10 segundos** exclusivamente em espera no estágio final. Como o tempo de transporte via pipe ou memória compartilhada é ordens de grandeza menor que 10 s, ambos os mecanismos ficam limitados pela taxa de consumo de P3 (bloqueando P1 e P2 quando os buffers enchem), resultando em tempos totais praticamente idênticos (11,63 ± 0,08 s no pipe e 11,70 ± 0,15 s na shm) — demonstrando que a troca do canal de IPC não acelera um pipeline limitado por gargalo de processamento/atraso no estágio consumidor.

#### Análise: Versão Sequencial (`seq`) vs. Versões Paralelas (`pipe` e `shm`)

A versão sequencial (`src/seq.c`, linhas 195–247) apresenta um desempenho fortemente competitivo nos experimentos sem atraso (A, B, C e D). Ela foi a mais rápida em A (0,0055 s) e C (1,632 s), sempre mais rápida que a shm, e ficou empatada com o pipe em B (0,188 contra 0,181 s) e D (1,709 contra 1,669 s), diferenças menores que um desvio padrão. Isso ocorre por três razões técnicas diretamente observáveis no código-fonte:

1. **Custo computacional muito baixo por registro:** as etapas P1 (`p1_ler_proximo_registro`, `src/seq.c`, linhas 55–121), P2 (`p2_eh_erro`, linhas 134–136) e P3 (`p3_processar_registro`, linhas 150–161) realizam operações extremamente leves em memória (parsing de linha curta com buffer de 64 KiB, uma comparação `status >= 400` e incrementos de inteiros).
2. **Ausência de overhead de processos e IPC:** a versão sequencial não paga o custo de criar três processos (`fork()`/`waitpid()`), gravar/ler arquivos temporários de métricas dos filhos, executar syscalls `read()`/`write()` ou operações de semáforos `sem_wait()`/`sem_post()` para cada uma das 1.000.000 de mensagens, nem sofre invalidação de cache entre núcleos ao transferir `msg_t` entre processos diferentes.
3. **Relação custo de computação vs. comunicação:** o paralelismo em pipeline só entrega ganho líquido sobre a execução sequencial quando o trabalho computacional das etapas é pesado o suficiente para amortizar o custo de sincronização e transferência de dados entre processos. Como neste problema o processamento por registro é da ordem de dezenas a centenas de nanossegundos, o overhead de IPC por mensagem individual rivaliza ou supera o próprio trabalho útil, explicando o excelente desempenho relativo de `--versao seq`.
