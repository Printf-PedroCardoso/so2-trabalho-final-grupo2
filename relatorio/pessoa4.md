# Contribuição da Pessoa 4: Relatório (Grupo 2: Comunicação Entre Processos)

**Autoria:** Adriano Faleiro Gregório (Pessoa 4)

> **Escopo entregue pela Pessoa 4:**
> - Geradores: `geradores/gerar_logs.py`, `geradores/referencia.py`, `geradores/gerar_entradas.sh`
> - Entradas: `entradas/exp_A.csv` a `exp_F.csv`; testes em `tests/` e saídas esperadas em `tests/esperado/`
> - Validação: `scripts/validar.sh`; ambiente: `scripts/coletar_ambiente.sh`
> - Docker: `Dockerfile`, `.dockerignore`, imagem `so2-grupo2`; `README.md`
> - Relatório: **Seção 2 (Ambiente)** e **Seção 3 (Validação)**

---

## Seção 2: Ambiente

### 2.1 Máquina e software

Os experimentos oficiais (A a F e containerização) rodaram na máquina da Pessoa 5. Os valores abaixo vêm de `resultados/ambiente.txt`, coletado nela com `sh scripts/coletar_ambiente.sh` em 06/12/2026.

| Item | Valor |
| --- | --- |
| Processador | Intel Core i5-1334U (13ª geração) |
| Núcleos físicos / processadores lógicos | 10 (2 de desempenho e 8 de eficiência, pela especificação da Intel) / 12 |
| Memória RAM | 15,7 GiB (7,6 GiB disponíveis para o Docker no WSL 2) |
| Sistema operacional do host | Windows, com Docker Desktop no backend WSL 2 |
| Kernel (VM do WSL 2 e container) | 6.18.58.1-microsoft-standard-WSL2 |
| Docker | 29.10.1 (cliente e servidor), cgroup v2 |
| Imagem base do container | `debian:bookworm-slim` (Debian 12) |
| Compilador | gcc (Debian 12.2.0-14+deb12u1) 12.2.0, dentro da imagem |
| Flags de compilação | `gcc -O2 -Wall -Wextra`, ligação com `-pthread -lrt` (`Makefile`); compila sem nenhum aviso |

O `ambiente.txt` também lista o kernel `3.6.10` e o `gcc.exe` 6.3.0 (MinGW). Esses valores são do Git Bash do Windows, onde o script de coleta rodou, e não entram nos experimentos: o programa é compilado e executado só dentro do container.

O container não tem kernel próprio: `uname -r` dentro dele mostra o mesmo kernel da VM do WSL 2. O limite `--cpus` também não muda o número de CPUs visíveis (`nproc` continua 12). Ele vira uma cota no cgroup v2: com `--cpus=1`, `/sys/fs/cgroup/cpu.max` vale `100000 100000` (100 ms de CPU a cada 100 ms); com `--cpus=2`, vale `200000 100000`.

A validação da Seção 3 rodou em outra máquina (Intel Core i9-13900HX, 32 processadores lógicos, mesmo Docker 29.10.1 e mesma imagem). Isso não afeta o resultado, porque a validação compara saídas de texto e não mede tempo.

### 2.2 Limites dos containers

Todos os testes e experimentos rodam na imagem `so2-grupo2`, construída pelo `Dockerfile` da raiz. O binário é compilado dentro da imagem, então todas as execuções usam o mesmo `./pipeline` e as mesmas flags.

| Execução | Limite de CPU | Limite de memória |
| --- | --- | --- |
| Validação (`scripts/validar.sh`) | sem limite | sem limite |
| Experimentos A a F (`scripts/rodar_experimentos.sh`) | `--cpus=2` em todas as 85 execuções (5 repetições × 17 configurações) | sem limite |
| Containerização (experimento C, `shm`, `scripts/rodar_containerizacao.sh`) | `--cpus=1` e `--cpus=2`, 5 repetições cada | sem limite |

O enunciado não fixa o limite de CPU dos experimentos A a F do Grupo 2. O valor `--cpus=2` é o padrão de `CPUS_PRINCIPAL` em `scripts/config.sh`.

`entradas/` e `resultados/` não fazem parte da imagem. Eles entram como volume (`-v`) em cada `docker run`, com `entradas/` montada como somente leitura. Assim os CSVs de métricas ficam no host e nenhuma execução consegue alterar as entradas.

### 2.3 Calibração das cargas

A subseção "Calibração das Cargas" do enunciado vale só para os grupos 1, 3 e 6, que usam `contar_primos`. O Grupo 2 não calibra cargas: o tamanho de cada experimento é fixado pelo enunciado em número de registros e percentual de erros.

### 2.4 Entradas

O enunciado pede que as entradas sejam geradas uma vez e reaproveitadas por todas as versões e repetições. `geradores/gerar_entradas.sh` cria todos os arquivos e não sobrescreve os que já existem (só com `--forcar`). Cada arquivo tem semente fixa, então gerar de novo produz o mesmo conteúdo.

`geradores/gerar_logs.py` segue as regras do enunciado: serviço sorteado entre `login`, `pagamento` e `consulta`; status 200 para requisições sem erro; status sorteado entre 400, 403, 404, 500 e 503 para as com erro; tempo de resposta sorteado entre 5 e 300 ms. O percentual de erros é exato: o script sorteia quais linhas terão erro, em vez de decidir linha a linha, e por isso `exp_A.csv` tem exatamente 200 erros em 1.000 registros.

| Arquivo | Registros | Erros | Semente | Tamanho | Experimentos |
| --- | --- | --- | --- | --- | --- |
| `entradas/exp_A.csv` | 1.000 | 20% (200) | 101 | 19 KB | A |
| `entradas/exp_B.csv` | 100.000 | 20% (20.000) | 102 | 2,1 MB | B |
| `entradas/exp_C.csv` | 1.000.000 | 20% (200.000) | 103 | 21,8 MB | C, E e containerização |
| `entradas/exp_D.csv` | 1.000.000 | 80% (800.000) | 104 | 21,8 MB | D |
| `entradas/exp_F.csv` | 10.000 | 100% (10.000) | 106 | 204 KB | F |

O experimento E usa o mesmo arquivo do C, porque os dois têm os mesmos parâmetros (1.000.000 de registros, 20% de erros). Assim, a única diferença entre E e C (versão `shm`) é a capacidade do buffer.

---

## Seção 3: Validação

### 3.1 Como a validação funciona

`scripts/validar.sh` roda `./pipeline` nas versões `seq`, `pipe` e `shm` sobre cada entrada e compara a saída com `diff` contra o arquivo correspondente em `tests/esperado/`. Cada execução tem limite de 300 s (`timeout`), para que um travamento apareça como falha em vez de parar a suíte. O resultado vai para `resultados/validacao.csv` e o script termina com código 0 só se as 24 execuções passarem.

As saídas esperadas não vêm do próprio programa em C. Elas são calculadas por `geradores/referencia.py`, uma implementação separada em Python que conta os erros por status e calcula a média com o mesmo formato de impressão. Se as três versões tivessem o mesmo erro de lógica em `src/seq.c`, compará-las só entre si não pegaria o problema; comparar com uma referência independente pega. Antes de gerar os arquivos, `gerar_entradas.sh` confere que `referencia.py` reproduz exatamente a saída do exemplo de 6 registros transcrita do enunciado.

Resultado: as 24 execuções passaram (8 entradas × 3 versões), registradas em `resultados/validacao.csv`. Comando (na raiz do projeto):

```sh
docker run --rm -v "$(pwd)/entradas:/app/entradas:ro" -v "$(pwd)/resultados:/app/resultados" so2-grupo2 sh scripts/validar.sh
```

### 3.2 Testes executados

| Teste | Entrada | Comportamento esperado | Resultado obtido |
| --- | --- | --- | --- |
| Exemplo do enunciado | `tests/exemplo_enunciado.csv` (6 registros) | 3 sem erro, 3 com erro; Status 403: 1, Status 500: 2; média 93.33 ms. Saída idêntica ao texto do enunciado | OK nas 3 versões |
| 0% de erros | `tests/zero_erros.csv` (1.000) | 1.000 sem erro, 0 com erro, nenhuma linha de status; última linha "Tempo médio de resposta dos erros: não aplicável" | OK nas 3 versões |
| 100% de erros | `tests/cem_erros.csv` (1.000) | 0 sem erro, 1.000 com erro; os 5 status em ordem crescente (400: 194, 403: 200, 404: 205, 500: 219, 503: 182); média 154.74 ms | OK nas 3 versões |
| 1 registro | `tests/um_registro.csv` | 1 com erro; Status 500: 1; média 113.00 ms | OK nas 3 versões |
| Experimento A | `entradas/exp_A.csv` (1.000) | 800 sem erro, 200 com erro; média 140.62 ms | OK nas 3 versões |
| Experimento B | `entradas/exp_B.csv` (100.000) | 80.000 sem erro, 20.000 com erro; média 152.82 ms | OK nas 3 versões |
| Experimento C | `entradas/exp_C.csv` (1.000.000) | 800.000 sem erro, 200.000 com erro; média 152.33 ms | OK nas 3 versões |
| Experimento D | `entradas/exp_D.csv` (1.000.000) | 200.000 sem erro, 800.000 com erro; média 152.46 ms | OK nas 3 versões |

Cada linha vale para as três versões: o teste só passa se `seq`, `pipe` e `shm` produzirem, cada uma, saída idêntica ao arquivo esperado (`diff` vazio) e terminarem com código 0. A contagem completa por status de cada caso está em `tests/esperado/`.

### 3.3 Cobertura

Os casos de borda testam caminhos diferentes do código: 0% de erros testa o ramo "não aplicável" e P3 sem receber nenhum registro; 100% de erros faz P2 repassar todas as mensagens; 1 registro testa o envio de uma única mensagem seguida da mensagem de fim. As entradas de 100.000 e 1.000.000 de registros passam muitas vezes pelos buffers circulares da versão `shm` (capacidade 100) e enchem o pipe de 64 KiB, o que testa o bloqueio do produtor quando o canal está cheio e a ordem das mensagens depois disso.

O experimento F (100% de erros com `--atraso-us 1000`) não entra na comparação por `diff`, porque o enunciado só pede A a D. Ele mede desempenho, não corretude.
