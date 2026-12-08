# Parte da Pessoa 2 - Relatório (Grupo 2)

**Autoria:** Nicole Gomes C. Yssob (Pessoa 2)

Arquivos feitos: `src/pipe_ipc.c`  
Partes do relatório: Seção 1 (diagrama e linhas da versão com pipes) e Questões 1 (pipes), 5 (pipes) e 7.

---

## Seção 1 - Arquitetura (versão com pipes)

Na versão com pipes (`--versao pipe`), o processo pai cria dois pipes anônimos antes dos `fork()`: `p12` para ligar P1 a P2, e `p23` para ligar P2 a P3. Os filhos herdam esses descritores abertos e cada um fecha logo no início as pontas que não usa. O pai também fecha os quatro descritores depois de criar os processos, evitando manter pontas abertas sem necessidade e garantindo que um leitor não fique travado esperando EOF caso outro estágio termine antes.

As etapas trocam a mesma struct `msg_t` (48 bytes) e chamam as mesmas funções de processamento da versão sequencial (`p1_ler_proximo_registro`, `p2_eh_erro`, `p3_processar_registro`, etc.). Como `write()` e `read()` em pipes podem transferir menos bytes do que o tamanho pedido em uma chamada só, o envio e a leitura foram feitos em laços dentro de `enviar_msg()` e `receber_msg()` até completar `sizeof(msg_t)`. O tempo gasto nessas chamadas é medido com `CLOCK_MONOTONIC` em cada filho e salvo nos arquivos temporários em `/tmp`. Depois que os três terminam no `waitpid()`, o pai lê esses arquivos e grava a linha no CSV.

```mermaid
graph LR
    CSV[entrada.csv] --> P1[P1 - Leitor]
    P1 -->|pipe p12| P2[P2 - Filtro]
    P2 -->|pipe p23| P3[P3 - Contador]
    P3 --> OUT[stdout]
    PAI[Processo Pai] --> P1
    PAI --> P2
    PAI --> P3
    P1 --> TMP[Arquivos /tmp]
    P2 --> TMP
    P3 --> TMP
    TMP --> PAI
    PAI --> M[resultados/metricas.csv]
```

### Linhas de código da implementação (`src/pipe_ipc.c`)

| O que faz | Arquivo | Linhas | Detalhes |
| --- | --- | --- | --- |
| Envio de mensagem no pipe | `src/pipe_ipc.c` | 7-25 | `enviar_msg()`: chama `write()` em laço até enviar toda a `msg_t` e soma o tempo de escrita. |
| Leitura de mensagem no pipe | `src/pipe_ipc.c` | 28-46 | `receber_msg()`: chama `read()` em laço tratando leituras parciais e soma o tempo de leitura. |
| Etapa P1 (leitor) | `src/pipe_ipc.c` | 48-87 | `processo_p1()`: lê o CSV, envia cada registro por `p12[1]`, manda a mensagem de fim e salva as métricas. |
| Etapa P2 (filtro) | `src/pipe_ipc.c` | 89-131 | `processo_p2()`: lê de `p12[0]`, repassa erros (`status >= 400`) e a mensagem de fim por `p23[1]`. |
| Etapa P3 (contador) | `src/pipe_ipc.c` | 133-166 | `processo_p3()`: lê de `p23[0]`, aplica atraso se houver, imprime o resumo e salva as métricas. |
| Criação dos pipes | `src/pipe_ipc.c` | 179-189 | `pipe(p12)` e `pipe(p23)` antes dos forks. |
| Criação dos filhos e fechamento de pontas | `src/pipe_ipc.c` | 194-233 | Três chamadas `fork()` com `close()` dos descritores não usados em cada filho e fechamento geral no pai. |
| Espera e medição do tempo total | `src/pipe_ipc.c` | 191-192, 235-243 | Marca o tempo antes do primeiro `fork()` e depois do último `waitpid()`. |
| Consolidação das métricas | `src/pipe_ipc.c` | 255-279 | Lê os arquivos temporários dos filhos e grava a linha final em `resultados/metricas.csv`. |

---

## Seção 5 - Respostas das questões

### Questão 1 (parte de pipes)

Quando P1 lê uma linha do CSV, ele preenche a struct `msg_t` (48 bytes) na sua memória e chama `enviar_msg()`, que executa `write()` (`src/pipe_ipc.c`, linha 14). Nessa chamada de sistema o processo passa para modo kernel e o SO copia os 48 bytes da memória de P1 para o buffer interno do pipe no kernel. Se o buffer estiver cheio, P1 fica bloqueado até liberar espaço.

No P2, a função `receber_msg()` chama `read()` (`src/pipe_ipc.c`, linha 35), fazendo outra chamada de sistema. Se não houver dados no pipe, o kernel bloqueia P2 até algo ser escrito; quando há bytes disponíveis, o kernel copia os 48 bytes do buffer do pipe para a variável `msg` na memória de P2.

Considerando o caso normal sem leituras ou escritas parciais, cada mensagem de P1 para P2 envolve 2 chamadas de sistema (`write` e `read`) e 2 cópias de dados: do espaço de usuário de P1 para o buffer do kernel, e do buffer do kernel para o espaço de usuário de P2.

### Questão 5 (parte de pipes)

No experimento F entram 10.000 registros com 100% de erro e um atraso de 1.000 µs (1 ms) por registro no P3 (`usleep(1000)` em `src/seq.c`, linha 159). Como todos os registros têm status de erro, P2 repassa os 10.000 itens para P3, totalizando cerca de 480 KB em cada pipe. Só o atraso no P3 já impõe um tempo mínimo perto de 10 segundos para o pipeline acabar.

Como o buffer padrão de um pipe no Linux tem 64 KB (pouco mais de 1.300 mensagens de 48 bytes) e P1 lê o arquivo muito mais rápido do que P3 consome, o pipe `p23` enche logo no começo. Quando isso acontece, o kernel bloqueia P2 no `write()` (`src/pipe_ipc.c`, linha 14) esperando P3 liberar espaço. Travado na escrita, P2 para de ler de `p12`, que também enche e bloqueia P1 no `write()`.

Com esse bloqueio em cadeia, tanto P1 quanto P2 passam quase toda a execução parados na escrita, o que aparece nos valores altos de `escrita_p1_s` (8,53 ± 0,09 s) e `escrita_p2_s` (10,06 ± 0,06 s) em `resultados/metricas.csv` (5 repetições), que respondem por 73% e 87% do `tempo_total_s` (11,63 ± 0,08 s). Já `leitura_p2_s` (0,016 ± 0,001 s) fica bem baixa, porque sempre que P2 volta a ler de `p12` já existem mensagens esperando no buffer.

Na versão shm (C=100), o tempo total é praticamente o mesmo (11,70 ± 0,15 s), já que o limite é o `usleep` de P3 e não o canal. A diferença está na folga: com 100 slots por buffer, contra cerca de 1.365 mensagens no pipe de 64 KB, P1 e P2 bloqueiam mais cedo e passam ainda mais tempo esperando para escrever (`escrita_p1_s` 11,40 s e `escrita_p2_s` 11,22 s, 97% e 96% do total).

### Questão 7

Para rodar P1, P2 e P3 em máquinas diferentes pela rede, a principal mudança seria no canal de comunicação. Pipes anônimos e memória compartilhada só funcionam na mesma máquina, pois pipes dependem de descritores herdados no `fork()` e de um buffer no mesmo kernel, e memória compartilhada precisa mapear a mesma RAM física. Em rede, os processos precisariam trocar mensagens usando sockets TCP ou alguma fila de mensagens.

A inicialização do sistema também mudaria. Em vez de um processo pai criar os três estágios com `fork()` e esperar o término no `waitpid()` (`src/pipe_ipc.c`, linhas 194-241), cada etapa rodaria como um programa separado em sua máquina, recebendo o IP e a porta do próximo estágio para abrir a conexão (P1 enviando para P2, e P2 enviando para P3).

Além disso, em vez de mandar os bytes crus da struct `msg_t` direto como é feito localmente, o ideal seria padronizar o formato da mensagem enviada pela rede (como texto delimitado ou um protocolo definido), evitando incompatibilidades entre máquinas diferentes. A coleta de métricas também precisaria ser alterada, já que os processos não compartilhariam a mesma pasta `/tmp` para gravar arquivos temporários (`metricas_salvar_filho` em `src/metricas.c`), exigindo enviar esses dados pela rede ou junto da mensagem de fim. Por último, como a rede está sujeita a atrasos e quedas, o código precisaria tratar erros de conexão e timeouts, além de lidar com o fato de cada máquina ter seu próprio relógio.