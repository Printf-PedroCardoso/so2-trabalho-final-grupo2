# Contribuição da Pessoa 5: Relatório (Grupo 2: Comunicação Entre Processos)

**Autoria:** Eduardo Souza Andrade (Pessoa 5)

> **Escopo entregue pela Pessoa 5:**
>
> - Automação: `scripts/config.sh`, `scripts/rodar_experimentos.sh`, `scripts/rodar_containerizacao.sh`, `scripts/rodar_tudo.sh`
> - Estatísticas e gráficos: `scripts/comum_p5.py`, `scripts/estatisticas.py`, `scripts/graficos.py`
> - Relatório: `scripts/gerar_relatorio.py`, `scripts/montar_relatorio.py`
> - Resultados: `resultados/metricas.csv`, `resultados/estatisticas*.csv`, `resultados/containerizacao/`, `resultados/graficos/`, `resultados/logs/`
> - Relatório: **Seção 4 (Resultados)**, **questões de containerização (Seção 5)** e **Seção 6 (Conclusão)**

Os números deste arquivo vêm dos mesmos CSVs usados por `scripts/gerar_relatorio.py`, que gera a versão em PDF (`resultados/relatorio_pessoa5.pdf`).

---

## Seção 4: Resultados

Tabelas com média ± desvio padrão amostral (n-1) das repetições válidas de cada configuração (execuções com falha foram descartadas e registradas em `resultados/falhas_execucao.csv`). Tempos em segundos; vazão em registros/s; `msgs_*` em unidades.

### Experimento A: 1.000 registros, 20% erros

| versão | cap. | atraso us | n | `tempo_total_s` | `vazao_reg_s` | `escrita_p1_s` | `escrita_p2_s` | `leitura_p2_s` | `leitura_p3_s` | `msgs_p1` | `msgs_p2` | `msgs_p3` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| seq | 100 | 0 | 5 | 0.005452 ± 0.00037 | 1.841e+05 ± 1.3e+04 | - | - | - | - | - | - | - |
| pipe | 100 | 0 | 5 | 0.006792 ± 0.00075 | 1.487e+05 ± 1.7e+04 | 0.0006078 ± 0.00018 | 0.0006494 ± 0.00027 | 0.004786 ± 0.00087 | 0.005422 ± 0.00075 | 1000 | 200 | 200 |
| shm | 100 | 0 | 5 | 0.008604 ± 0.0019 | 1.198e+05 ± 2e+04 | 0.001132 ± 0.00058 | 0.0004478 ± 0.00027 | 0.006811 ± 0.0017 | 0.007258 ± 0.0016 | 1000 | 200 | 200 |

### Experimento B: 100.000 registros, 20% erros

| versão | cap. | atraso us | n | `tempo_total_s` | `vazao_reg_s` | `escrita_p1_s` | `escrita_p2_s` | `leitura_p2_s` | `leitura_p3_s` | `msgs_p1` | `msgs_p2` | `msgs_p3` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| seq | 100 | 0 | 5 | 0.1878 ± 0.015 | 5.35e+05 ± 3.9e+04 | - | - | - | - | - | - | - |
| pipe | 100 | 0 | 5 | 0.1805 ± 0.02 | 5.592e+05 ± 5.9e+04 | 0.03719 ± 0.0058 | 0.03678 ± 0.013 | 0.1394 ± 0.0084 | 0.1789 ± 0.02 | 100000 | 20000 | 20000 |
| shm | 100 | 0 | 5 | 0.2318 ± 0.051 | 4.482e+05 ± 9.7e+04 | 0.08817 ± 0.043 | 0.02818 ± 0.01 | 0.1995 ± 0.041 | 0.2301 ± 0.051 | 100000 | 20000 | 20000 |

### Experimento C: 1.000.000 registros, 20% erros

| versão | cap. | atraso us | n | `tempo_total_s` | `vazao_reg_s` | `escrita_p1_s` | `escrita_p2_s` | `leitura_p2_s` | `leitura_p3_s` | `msgs_p1` | `msgs_p2` | `msgs_p3` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| seq | 100 | 0 | 5 | 1.632 ± 0.12 | 6.152e+05 ± 4.5e+04 | - | - | - | - | - | - | - |
| pipe | 100 | 0 | 5 | 1.835 ± 0.24 | 5.517e+05 ± 6.3e+04 | 0.3841 ± 0.076 | 0.3802 ± 0.092 | 1.417 ± 0.2 | 1.824 ± 0.24 | 1000000 | 200000 | 200000 |
| shm | 100 | 0 | 5 | 2.237 ± 0.19 | 4.498e+05 ± 4e+04 | 0.8101 ± 0.15 | 0.2889 ± 0.055 | 1.914 ± 0.14 | 2.227 ± 0.19 | 1000000 | 200000 | 200000 |

### Experimento D: 1.000.000 registros, 80% erros

| versão | cap. | atraso us | n | `tempo_total_s` | `vazao_reg_s` | `escrita_p1_s` | `escrita_p2_s` | `leitura_p2_s` | `leitura_p3_s` | `msgs_p1` | `msgs_p2` | `msgs_p3` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| seq | 100 | 0 | 5 | 1.709 ± 0.13 | 5.877e+05 ± 4.1e+04 | - | - | - | - | - | - | - |
| pipe | 100 | 0 | 5 | 1.669 ± 0.049 | 5.997e+05 ± 1.8e+04 | 0.3009 ± 0.0068 | 0.5086 ± 0.061 | 1.11 ± 0.04 | 1.638 ± 0.049 | 1000000 | 800000 | 800000 |
| shm | 100 | 0 | 5 | 2.172 ± 0.061 | 4.607e+05 ± 1.3e+04 | 0.7586 ± 0.047 | 0.5229 ± 0.014 | 1.601 ± 0.05 | 2.141 ± 0.061 | 1000000 | 800000 | 800000 |

### Experimento E: 1.000.000 registros, 20% erros, shm com C = 10/100/1000

| versão | cap. | atraso us | n | `tempo_total_s` | `vazao_reg_s` | `escrita_p1_s` | `escrita_p2_s` | `leitura_p2_s` | `leitura_p3_s` | `msgs_p1` | `msgs_p2` | `msgs_p3` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| shm | 10 | 0 | 5 | 7.934 ± 0.63 | 1.266e+05 ± 9.3e+03 | 6.1 ± 0.59 | 1.235 ± 0.13 | 6.652 ± 0.5 | 7.918 ± 0.63 | 1000000 | 200000 | 200000 |
| shm | 100 | 0 | 5 | 2.192 ± 0.14 | 4.579e+05 ± 3e+04 | 0.8137 ± 0.12 | 0.2802 ± 0.042 | 1.878 ± 0.11 | 2.182 ± 0.14 | 1000000 | 200000 | 200000 |
| shm | 1000 | 0 | 5 | 1.525 ± 0.065 | 6.567e+05 ± 2.9e+04 | 0.1908 ± 0.016 | 0.3513 ± 0.077 | 1.138 ± 0.046 | 1.516 ± 0.065 | 1000000 | 200000 | 200000 |

### Experimento F: 10.000 registros, 100% erros, atraso de 1000 us no P3

| versão | cap. | atraso us | n | `tempo_total_s` | `vazao_reg_s` | `escrita_p1_s` | `escrita_p2_s` | `leitura_p2_s` | `leitura_p3_s` | `msgs_p1` | `msgs_p2` | `msgs_p3` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| pipe | 100 | 1000 | 5 | 11.63 ± 0.078 | 859.8 ± 5.7 | 8.533 ± 0.09 | 10.06 ± 0.064 | 0.01546 ± 0.0011 | 0.05697 ± 0.004 | 10000 | 10000 | 10000 |
| shm | 100 | 1000 | 5 | 11.7 ± 0.15 | 855.1 ± 11 | 11.4 ± 0.14 | 11.22 ± 0.12 | 0.3531 ± 0.036 | 0.3437 ± 0.046 | 10000 | 10000 | 10000 |

### Gráficos

![Figura 1: Tempo total, experimentos A–D.](../resultados/graficos/tempo_A_D.png)

*Figura 1: Tempo total, experimentos A–D.*

![Figura 2: Vazão, experimentos A–D.](../resultados/graficos/vazao_A_D.png)

*Figura 2: Vazão, experimentos A–D.*

![Figura 3: Experimento E, efeito da capacidade do buffer (shm).](../resultados/graficos/E_capacidade.png)

*Figura 3: Experimento E, efeito da capacidade do buffer (shm).*

![Figura 4: Experimento F, tempos de escrita e leitura (pipe × shm).](../resultados/graficos/F_tempos.png)

*Figura 4: Experimento F, tempos de escrita e leitura (pipe × shm).*

---

## Seção 5 (parte): Questões de containerização

Configuração: Experimento C com memória compartilhada (1.000.000 registros, 20% de erros, C = 100), em containers com **`--cpus=1`** e **`--cpus=2`**, 5 repetições cada; `docker stats --no-stream` a cada 1 s e `HostConfig.NanoCpus` via `docker inspect` antes de cada rodada.

| limite | n | tempo_total_s | tempo container (inspect) s | CPU % médio (stats) | CPU % máx (stats) | mem. máx MiB | amostras stats |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `--cpus=1` | 5 | 2.436 ± 0.24 | 2.561 ± 0.24 | 65.15 ± 8.2 | 65.15 ± 8.2 | 2.048 ± 0.4 | 1 ± 0 |
| `--cpus=2` | 5 | 2.299 ± 0.11 | 2.411 ± 0.11 | 59.59 ± 1.8 | 59.59 ± 1.8 | 2.205 ± 0.26 | 1 ± 0 |

![Containerização](../resultados/graficos/containerizacao.png)

### Q1. Qual subsistema do kernel Linux limita o uso de CPU dos containers?

Os **cgroups** (control groups), por meio do controlador de CPU. O Docker traduz `--cpus=N` em uma cota do escalonador CFS: o grupo pode usar N × período de tempo de CPU por período (cgroup v2: arquivo `cpu.max`; cgroup v1: `cpu.cfs_quota_us` e `cpu.cfs_period_us`). No `docker inspect`, o valor aparece em `HostConfig.NanoCpus` (N × 10^9), registrado em `resultados/containerizacao/nanocpus.csv`.

### Q2. Qual mecanismo garante que cada container enxergue uma árvore de processos isolada?

Os **namespaces de PID** (`CLONE_NEWPID`). Dentro do container, o primeiro processo tem PID 1 e só enxerga seus descendentes; no host, os mesmos processos aparecem com outros PIDs.

### Q3. Containers executam kernels próprios, como máquinas virtuais?

**Não.** Containers são processos do host isolados por namespaces e limitados por cgroups; todos compartilham o **mesmo kernel** do host (`uname -r` dentro e fora do container retorna a mesma versão). Já uma máquina virtual roda um kernel de convidado completo sobre um hipervisor.

### Q4. Como a mudança do limite de CPU afetou o tempo de execução e o consumo no docker stats?

No Experimento C (shm), o tempo total médio foi **2.44 s** com `--cpus=1` e **2.3 s** com `--cpus=2` (razão 1.06×; desvios em 2.436 ± 0.24 e 2.299 ± 0.11). Com 1 CPU os três processos (P1, P2, P3) disputam a mesma cota e se revezam; com 2 CPUs podem executar em paralelo, o que reduz o tempo. No `docker stats`, o CPU % máximo médio foi 65% (limite 100%) e 60% (limite 200%); nessa métrica 100% equivale a 1 CPU. Amostras válidas por rodada: 1.0 e 1.0.

> **Nota:** interpretação gerada automaticamente a partir dos dados: revisar antes de entregar. O `docker stats --no-stream` leva cerca de 1–2 s por amostra e o Experimento C dura poucos segundos, então há poucas amostras por rodada; por isso o relatório também usa o tempo do container (`StartedAt`/`FinishedAt` do `docker inspect`) e o tempo medido pelo programa.

---

## Seção 6: Conclusão

> **Nota:** os fatos abaixo foram extraídos automaticamente de `metricas.csv` (médias das repetições). Revisar e reescrever em texto corrido antes da entrega.

- Experimento A: menor tempo total em **seq** (ordem crescente: seq 0.00545 s, pipe 0.00679 s, shm 0.0086 s).
- Experimento B: menor tempo total em **pipe** (ordem crescente: pipe 0.181 s, seq 0.188 s, shm 0.232 s).
- Experimento C: menor tempo total em **seq** (ordem crescente: seq 1.63 s, pipe 1.83 s, shm 2.24 s).
- Experimento D: menor tempo total em **pipe** (ordem crescente: pipe 1.67 s, seq 1.71 s, shm 2.17 s).
- Experimento E (shm): C=10: 7.93 s; C=100: 2.19 s; C=1000: 1.52 s.
- Experimento F (P3 lento): pipe: 11.6 s; shm: 11.7 s. Com o último estágio lento, o tempo total tende ao tempo do estágio mais lento e P1/P2 passam o tempo bloqueados nas escritas.
- F/pipe: `escrita_p1_s` = 8.53 s de 11.6 s totais (73%).
- F/shm: `escrita_p1_s` = 11.4 s de 11.7 s totais (97%).
- Containerização (C, shm): ver Seção 5; tempos por limite de CPU na tabela acima.

### Limitações técnicas a registrar (confirmar com as observações do grupo)

- Pipes: buffer do kernel de 64 KiB por padrão; com consumidor lento, os produtores bloqueiam em `write()` (Experimento F).
- Memória compartilhada: a sincronização é responsabilidade do programa (semáforos); capacidade C pequena aumenta bloqueios (Experimento E).
- `docker stats` tem granularidade de ~1 s e é pouco representativo em execuções curtas; os valores absolutos dependem da máquina (ver Seção 2, Ambiente).
- Os tempos refletem uma máquina e um limite de CPU específicos (`--cpus=2` nos experimentos A–F).
