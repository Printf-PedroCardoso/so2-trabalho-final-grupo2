# Contribuição da Pessoa 3 — Relatório (Grupo 2: Comunicação Entre Processos)

> **Escopo entregue pela Pessoa 3:**
> - Código: `src/shm_ipc.c` (versão `--versao shm`, `executar_shm()`)
> - Relatório: **Seção 1 (Arquitetura da versão shm + linhas de código)** e **Questões 1 (parte shm), 3, 4 e 5 (parte shm)**

> **Origem dos valores medidos:** `resultados/metricas.csv`, gerado em um container Debian (bookworm, gcc, 16 CPUs visíveis) com `./pipeline` compilado por `make`. Experimento E: **3 repetições** por capacidade (o enunciado pede 5). Experimento F: **1 repetição** por versão. Os valores servem de referência; a Pessoa 5 deve refazer as 5 repetições no ambiente oficial e atualizar as médias (veja "Pendências" no fim).

---

## Seção 1 — Arquitetura da Versão de Memória Compartilhada (`--versao shm`)

### 1.1 Visão geral

`executar_shm()` (`src/shm_ipc.c`) cria, **antes do `fork()`**, uma única região anônima compartilhada com `mmap(MAP_SHARED | MAP_ANONYMOUS)`. A região contém dois buffers circulares consecutivos (P1→P2 e P2→P3), cada um com `C` slots de `msg_t` (48 bytes), `C = --capacidade` (padrão 100). Como a região é criada antes do `fork()`, os três filhos herdam o mesmo mapeamento e enxergam os mesmos quadros físicos (sem Copy-on-Write, por ser `MAP_SHARED`).

Cada buffer (`buffer_t`) guarda, dentro da própria região:

- `vagas` (`sem_t`, `sem_init(&sem, 1, C)`): conta slots livres;
- `itens` (`sem_t`, `sem_init(&sem, 1, 0)`): conta slots ocupados;
- `cauda`: índice de inserção, alterado **só pelo produtor**;
- `cabeca`: índice de remoção, alterado **só pelo consumidor**;
- `slots[C]`: as mensagens.

Cada buffer tem exatamente um produtor e um consumidor, e os índices são separados. Por isso não há mutex (o comentário está em `src/shm_ipc.c`, linhas 13–21). Cada operação insere ou remove **uma** mensagem. As funções P1/P2/P3 de `src/seq.c` são as mesmas das outras versões.

### 1.2 Diagrama

```mermaid
flowchart LR
    PAI["Processo pai\nexecutar_shm()\nmmap + sem_init antes do fork\nwaitpid / consolida métricas"]
    CSV[("entrada.csv")]
    subgraph REGIAO["Região mmap MAP_SHARED|MAP_ANONYMOUS (2 buffers circulares)"]
        direction LR
        subgraph B12["Buffer 1 (P1 -> P2)"]
            V1["sem vagas = C"]
            I1["sem itens = 0"]
            S1["slots[0..C-1] msg_t\ncauda (só P1) / cabeca (só P2)"]
        end
        subgraph B23["Buffer 2 (P2 -> P3)"]
            V2["sem vagas = C"]
            I2["sem itens = 0"]
            S2["slots[0..C-1] msg_t\ncauda (só P2) / cabeca (só P3)"]
        end
    end
    PAI -->|"fork"| P1["P1 - Leitor\nprocesso_p1()"]
    PAI -->|"fork"| P2["P2 - Filtro\nprocesso_p2()"]
    PAI -->|"fork"| P3["P3 - Contador\nprocesso_p3()\nusleep(U) por registro"]
    CSV --> P1
    P1 -->|"buffer_inserir:\nwait(vagas) -> copia -> cauda++ -> post(itens)"| S1
    S1 -->|"buffer_remover:\nwait(itens) -> copia -> cabeca++ -> post(vagas)"| P2
    P2 -->|"só erros (status >= 400)\n+ msg de fim (tipo=1)"| S2
    S2 --> P3
    P3 --> OUT[("stdout\nResumo consolidado")]
    P1 -.->|"msg fim: lidos"| P2
    P2 -.->|"msg fim: sem_erro"| P3
    P1 & P2 & P3 -->|"metricas_salvar_filho\n(/tmp/pipeline_metricas_*.tmp)"| TMP[("arquivos temporários")]
    TMP --> PAI
    PAI --> MCSV[("resultados/metricas.csv\ncolunas capacidade, escrita_*, leitura_*, msgs_*")]
```

Fluxo da mensagem de fim: P1 cria a mensagem `tipo = 1` com `lidos` (`p1_criar_msg_fim`) e a insere no buffer 1. P2 a remove, preenche `sem_erro` (`p2_completar_msg_fim`) e a insere no buffer 2. P3 a remove e chama `p3_processar_fim`. Cada filho grava suas métricas em arquivo temporário, e o pai as consolida depois do último `waitpid()`. Se algum filho terminar com erro, o pai dá `SIGKILL` nos demais (para ninguém ficar preso em `sem_wait`) e apaga os temporários.

### 1.3 Mapeamento exato de arquivos e linhas de código (Pessoa 3)

| Mecanismo / Componente | Arquivo | Linhas | Descrição |
| --- | --- | --- | --- |
| Estrutura do buffer e justificativa de não usar mutex | `src/shm_ipc.c` | 13–28 | `buffer_t` (`vagas`, `itens`, `cabeca`, `cauda`, `slots[]`) e comentário do esquema 1 produtor / 1 consumidor. |
| Criação da região compartilhada | `src/shm_ipc.c` | 244–252 | `mmap(MAP_SHARED \| MAP_ANONYMOUS)` antes do `fork()` e divisão em `b12` e `b23`. Checagens de estouro e do limite de `C` em 218–233. |
| Inicialização dos semáforos (`sem_init`) | `src/shm_ipc.c` | 74–87 (`sem_init` em 77 e 81); chamadas em 254–262 | `buffer_iniciar()`: `vagas = C`, `itens = 0`, `pshared = 1`. |
| Inserção (produtor) | `src/shm_ipc.c` | 40–55 (núcleo 44–51) | `buffer_inserir()`: `sem_wait(vagas)` → copia `msg` em `slots[cauda]` → `cauda = (cauda+1) % C` → `sem_post(itens)`. O `EINTR` é tratado em `sem_wait_eintr` (30–38). |
| Remoção (consumidor) | `src/shm_ipc.c` | 57–72 (núcleo 61–67) | `buffer_remover()`: `sem_wait(itens)` → copia `slots[cabeca]` → `cabeca = (cabeca+1) % C` → `sem_post(vagas)`. |
| Etapa P1 | `src/shm_ipc.c` | 94–132 | `processo_p1()`: lê o CSV, insere cada registro e depois a mensagem de fim (118). |
| Etapa P2 | `src/shm_ipc.c` | 134–173 | `processo_p2()`: remove, filtra com `p2_eh_erro` (154) e repassa a mensagem de fim completada (146–147). |
| Etapa P3 | `src/shm_ipc.c` | 175–207 | `processo_p3()`: remove, chama `p3_processar_registro` com `atraso_us` (193) e `p3_processar_fim` (189). |
| Medição de tempos | `src/shm_ipc.c` | 42, 52–53 (inserção); 59, 69–70 (remoção); 269 e 329 (total) | `tempo_agora`/`tempo_decorrido_s` (`CLOCK_MONOTONIC`) envolvem **todo** o `buffer_inserir`/`buffer_remover`, incluindo a espera nos semáforos. O tempo total vai do 1º `fork` ao último `waitpid`. |
| `fork()` / `waitpid()` e tratamento de falhas | `src/shm_ipc.c` | 271–285 (fork); 287–327 (waitpid e encerramento dos demais) | Laço de `fork` dos três filhos, encerramento por `SIGKILL` em caso de falha e recolhimento de todos. |
| Consolidação das métricas | `src/shm_ipc.c` | 341–367 | `metricas_carregar_filho` e `metricas_registrar_csv`. |
| Limpeza (`sem_destroy` / `munmap`) | `src/shm_ipc.c` | 89–92 (`buffer_destruir`); 331–333 | `sem_destroy` nos 4 semáforos e `munmap` da região. Também há `munmap` nos caminhos de erro (255, 260). |
| Remoção de temporários em falha | `src/shm_ipc.c` | 209–213, 335–339 | `limpar_temporarios()`. |

---

## Seção 5 — Respostas às Questões (Questões 1 (shm), 3, 4 e 5 (shm))

### Questão 1 (parte shm) — Caminho de uma mensagem de P1 até P2, cópias de dados e chamadas de sistema

**Caminho (código: `src/shm_ipc.c`, `buffer_inserir` 40–55 e `buffer_remover` 57–72):**

1. P1 monta o `msg_t` em uma variável local (`p1_ler_proximo_registro`, linha ~105).
2. `buffer_inserir`: `sem_wait(&b->vagas)` (linha 44). Se `vagas > 0`, o semáforo é decrementado em espaço de usuário, com uma operação atômica. O kernel só entra em jogo quando `vagas == 0` (chamada `futex(FUTEX_WAIT)`).
3. **Cópia 1:** `b->slots[b->cauda] = *msg` (linha 45), da variável local de P1 para o slot na região compartilhada. Em seguida, avança `cauda` e faz `sem_post(&b->itens)` (linha 47). O `post` só chama `futex(FUTEX_WAKE)` se P2 estiver dormindo em `itens`.
4. P2, em `buffer_remover`, faz `sem_wait(&b->itens)` (linha 61). Se `itens > 0`, é só espaço de usuário. Depois faz a **cópia 2:** `*msg = b->slots[b->cabeca]` (linha 62), do slot para a variável local de P2, e `sem_post(&b->vagas)`.

**Resumo para shm:** são 2 cópias de 48 bytes, ambas em espaço de usuário (nenhuma passa pelo kernel). No caminho rápido, sem bloqueio, são **0 chamadas de sistema** por mensagem. Cada bloqueio custa 1 `futex(WAIT)` no lado que dorme e 1 `futex(WAKE)` no lado que acorda. Isso resulta do comportamento do `sem_wait`/`sem_post` da glibc e da leitura do código. **Não medi contagem de syscalls** (sem `strace`/`perf` neste ambiente), então esse número é uma análise, não uma medição.

**Comparação com o pipe (`src/pipe_ipc.c`, `enviar_msg` e `receber_msg`):** cada mensagem exige um `write()` e um `read()` por salto, ou seja, **pelo menos 2 chamadas de sistema por mensagem** (podem ser mais com escrita ou leitura parcial). Os dados fazem 2 cópias mediadas pelo kernel (usuário→buffer do pipe, buffer do pipe→usuário). O número de cópias é o mesmo da shm (2), mas no pipe cada cópia está atrelada a uma transição usuário↔kernel. Na shm, as cópias são `memcpy` de 48 bytes sem troca de modo, e a sincronização só entra no kernel quando há bloqueio. Esse custo menor por mensagem é o que se espera da shm quando os buffers não ficam cheios nem vazios a todo instante. A Questão 4 mostra o outro lado: com buffer pequeno, os bloqueios (futex) dominam.

### Questão 3 — O que aconteceria sem os semáforos?

Sem `vagas` e `itens`, produtor e consumidor acessariam os slots sem coordenação (e sem mutex, pois só há dois lados por buffer). O que cada semáforo protege no código:

- **`vagas`** (`sem_wait` na linha 44, `sem_post` na linha 64): impede que o produtor escreva em `slots[cauda]` enquanto esse slot ainda não foi lido. Sem ele, com o consumidor lento (por exemplo P3 com `usleep`, Experimento F), o produtor daria a volta no buffer e **sobrescreveria mensagens não lidas**, perdendo registros. O resumo final de P3 teria `Total de registros` menor que o real e `lidos` ≠ soma de `sem_erro` + erros.
- **`itens`** (`sem_wait` na linha 61, `sem_post` na linha 47): impede que o consumidor leia `slots[cabeca]` antes de o produtor escrever. Sem ele, o consumidor leria **posição vazia ou lixo** (zeros ou resto de uma volta anterior), **duplicaria** mensagens (relendo o mesmo slot) e poderia consumir a mensagem de fim (`tipo = 1`) fora de ordem. O resultado do pipeline ficaria diferente do `seq`.
- Além da correção, os semáforos **bloqueiam** o processo em vez de fazê-lo girar. Sem eles, a única forma de esperar seria **espera ativa** (laço consultando `cauda`/`cabeca`), que consome 100% de CPU em P1, P2 e P3 e piora com mais processos do que núcleos.
- **Visibilidade de memória:** sem `sem_post`/`sem_wait`, não haveria a ordenação que garante que a cópia do slot (linha 45) seja vista pelo consumidor antes do incremento de `itens`. Em CPU com ordenação fraca de memória, o consumidor poderia ver o índice atualizado e dados antigos. O `sem_post` (liberação) e o `sem_wait` (aquisição) fornecem essa ordenação (comentário nas linhas 19–20).

Não executei uma versão sem semáforos, então essas consequências são análise do código, não resultado medido.

### Questão 4 — Impacto do tamanho do buffer (Experimento E)

**Experimento E:** 1.000.000 de registros, 20% de erros, `--versao shm`, atraso 0, capacidades 10, 100 e 1.000. Fonte: `resultados/metricas.csv`, linhas `E,shm,...` (3 repetições). Médias aritméticas:

| Capacidade C | Tempo total (s) | Vazão (reg/s) | `escrita_p1_s` | `escrita_p2_s` | `leitura_p2_s` | `leitura_p3_s` |
| --- | --- | --- | --- | --- | --- | --- |
| 10 | 5,80 (5,28–6,13) | 173.244 | 5,59 | 2,28 | 3,47 | 5,78 |
| 100 | 1,98 (1,75–2,21) | 510.749 | 1,83 | 0,91 | 1,02 | 1,97 |
| 1.000 | 1,31 (1,19–1,42) | 766.406 | 1,17 | 0,62 | 0,65 | 1,30 |

**Análise:**

1. **Aumentar C reduziu todos os tempos.** De C=10 para C=1000, o tempo total caiu de ~5,8 s para ~1,3 s (queda de ~4,4×) e a vazão subiu de ~173 mil para ~766 mil reg/s. O maior ganho está entre 10 e 100 (~2,9×). De 100 para 1000 o ganho é menor (~1,5×), com retorno decrescente.
2. **Onde o tempo foi gasto.** Em C=10, os três processos passam quase todo o tempo dentro de `buffer_inserir`/`buffer_remover` (código nas linhas 40–72), que inclui a espera nos semáforos: P1 gasta `escrita_p1_s` = 5,59 s (~96% dos 5,80 s), P2 gasta `leitura_p2_s` + `escrita_p2_s` = 3,47 + 2,28 = 5,75 s (~99%) e P3 gasta `leitura_p3_s` = 5,78 s (~99%). Nenhuma etapa fica ocupada processando; todas estão bloqueadas quase o tempo todo. Portanto, **nenhuma etapa é o gargalo de processamento**: o custo dominante é a própria sincronização, isto é, o ciclo de bloqueio e acordada entre processos. Esse custo encolhe quando C cresce: a espera somada de P2 cai de 5,75 s (C=10) para 1,93 s (C=100) e 1,27 s (C=1000).
3. **Por que buffer pequeno piora (hipótese coerente com os dados):** com C=10, o produtor enche o buffer após 10 mensagens e dorme em `futex`, e o consumidor o acorda a cada poucas mensagens. Isso gera muitas trocas de contexto e acordadas por mensagem. Com C=1000, cada bloqueio é amortizado sobre centenas de mensagens, e a maioria das operações fica no caminho rápido (sem syscall). **Não medi** trocas de contexto nem syscalls; a explicação é coerente com os tempos de espera acima, mas não foi confirmada com `strace`/`perf`.
4. A dispersão entre repetições é alta para C=100 e C=1000 (por exemplo, C=100 variou de 1,75 s a 2,21 s), porque o escalonamento dos três processos varia entre execuções. Por isso, as médias finais devem usar as 5 repetições.

### Questão 5 (parte shm) — Experimento F: onde P1 e P2 passaram o tempo

**Experimento F:** 10.000 registros, 100% de erros, `--atraso-us 1000`, `--capacidade 100` (padrão para shm). Fonte: `resultados/metricas.csv`, linhas `F,...` (1 repetição por versão).

| Versão | Tempo total (s) | `escrita_p1_s` | `escrita_p2_s` | `leitura_p2_s` | `leitura_p3_s` |
| --- | --- | --- | --- | --- | --- |
| `shm` (C=100) | 11,41 | 11,17 | 11,04 | 0,26 | 0,27 |
| `pipe` | 11,49 | 8,41 | 9,95 | 0,004 | 0,026 |

**Resposta (shm):** P3 executa `usleep(1000)` por registro (`src/seq.c`, `p3_processar_registro`, chamada em `src/shm_ipc.c:193`), então só consome ~1 mensagem por ms, e o tempo total de ~11,4 s é dominado por esse piso de 10 s. O efeito se propaga para trás:

1. O buffer 2 (P2→P3) enche, e **P2 passa ~11,04 s (97% do total) bloqueado em `sem_wait(&b2->vagas)`** dentro de `buffer_inserir` (`escrita_p2_s`).
2. Com P2 parado, o buffer 1 (P1→P2) também enche, e **P1 passa ~11,17 s (98% do total) bloqueado em `sem_wait(&b1->vagas)`** (`escrita_p1_s`).
3. P3, ao contrário, quase não espera: `leitura_p3_s` = 0,27 s, porque sempre há item pronto no buffer 2. P2 espera pouco por itens (`leitura_p2_s` = 0,26 s).

**Comparação com o pipe:** a estrutura é a mesma. P1 e P2 passam a maior parte do tempo bloqueados, no pipe em `write()` (pipe cheio) e na shm em `sem_wait(vagas)`. O tempo total é praticamente igual (11,49 s no pipe contra 11,41 s na shm), porque o gargalo é o `usleep` de P3 e não o canal. A diferença está em **quanto cada canal absorve de folga**: o pipe tem 64 KiB por canal (~1.365 mensagens de 48 bytes) contra 100 slots da shm com C=100. O pipe deixa P1 e P2 avançarem mais antes de bloquear (`escrita_p1_s` 8,41 s e `escrita_p2_s` 9,95 s, contra 11,17 s e 11,04 s). A diferença de ~1,1 s em P2 e ~2,8 s em P1 é compatível com ~1.265 mensagens a mais de folga em um canal (P2) e em dois canais (P1) a ~1 ms por mensagem. Essa é uma estimativa feita a partir dos números, não medida diretamente. Como o tempo total fica limitado pelo consumidor, trocar pipe por shm ou aumentar C **não reduz o tempo total** no Experimento F; só muda em qual chamada P1 e P2 esperam.

---

## Pendências

- **Pendente — médias finais de E e F:** os números acima vêm de 3 repetições (E) e 1 repetição (F) em container Debian com 16 CPUs visíveis. O enunciado pede 5 repetições no ambiente oficial. A Pessoa 5 deve refazer e atualizar as tabelas.
- **Pendente — contagem de syscalls / trocas de contexto:** as afirmações sobre `futex` e trocas de contexto (Questões 1 e 4) são análise do código e da glibc, não medição (`strace`/`perf` não foram usados). A pessoa que for confirmar pode rodar `strace -c -f ./pipeline ... --versao shm` e `--versao pipe`.
