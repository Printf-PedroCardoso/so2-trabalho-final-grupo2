# SO II — Trabalho final, Grupo 2: comunicação entre processos

Pipeline de 3 processos (leitor → filtro → contador) que processa um log CSV de servidor web, em três versões: sequencial, com pipes e com memória compartilhada.

## Integrantes

| Pessoa | Integrante | Responsabilidade |
| --- | --- | --- |
| 1 | Pedro Cardoso da Mata | Base em C, versão sequencial e métricas |
| 2 | Nicole Gomes C. Yssob | Versão com pipes |
| 3 | Matheus Alves da Costa | Versão com memória compartilhada |
| 4 | Adriano Faleiro Gregório | Geradores, validação e Docker |
| 5 | Eduardo Souza Andrade | Experimentos, estatísticas, gráficos e relatório final |

## Estrutura

| Caminho | Conteúdo |
| --- | --- |
| `src/` | Código-fonte em C (`./pipeline`) |
| `geradores/` | `gerar_logs.py` (gerador de CSV), `referencia.py` (saída esperada, sem usar o C) e `gerar_entradas.sh` (gera tudo de uma vez) |
| `entradas/` | Entradas dos experimentos A–F, geradas uma única vez |
| `tests/` | Entradas dos testes de validação e saídas esperadas em `tests/esperado/` |
| `scripts/` | `validar.sh` (testes com `diff`), `coletar_ambiente.sh` e os scripts de experimentos, estatísticas, gráficos e montagem do relatório |
| `resultados/` | CSVs produzidos (`metricas.csv`, `validacao.csv`, `ambiente.txt`, `estatisticas.csv`, ...), logs e gráficos `.png` |
| `Dockerfile` | Imagem usada em todos os testes e experimentos |
| `relatorio/` | Partes do relatório escritas por cada integrante |
| `relatorio.pdf` | Relatório final consolidado em PDF |

Todos os comandos abaixo rodam na raiz do projeto. No Windows, recomenda-se usar WSL2 (Ubuntu) ou PowerShell com o Docker Desktop ligado (no PowerShell, troque `"$(pwd)"` por `"${PWD}"` e junte numa linha só os comandos quebrados com `\`; no Git Bash/UCRT64, defina `export MSYS_NO_PATHCONV=1 MSYS2_ARG_CONV_EXCL="*"` antes de rodar comandos Docker).

## 1. Construir ou carregar a imagem Docker

```sh
docker build -t so2-grupo2 .
```

Para usar a imagem exportada em vez de construir:

```sh
docker load -i so2-grupo2.tar
```

Para exportar a imagem para a entrega:

```sh
docker save -o so2-grupo2.tar so2-grupo2
```

## 2. Gerar os arquivos de entrada

As entradas já estão em `entradas/` e `tests/`. O gerador não sobrescreve arquivos existentes, para que todas as execuções usem exatamente os mesmos arquivos. Para gerar do zero (as sementes são fixas, então o conteúdo sai igual):

```sh
docker run --rm -v "$(pwd)/entradas:/app/entradas" -v "$(pwd)/tests:/app/tests" \
    so2-grupo2 sh geradores/gerar_entradas.sh --forcar
```

| Arquivo | Registros | Erros | Usado em |
| --- | --- | --- | --- |
| `entradas/exp_A.csv` | 1.000 | 20% | Experimento A |
| `entradas/exp_B.csv` | 100.000 | 20% | Experimento B |
| `entradas/exp_C.csv` | 1.000.000 | 20% | Experimentos C e E, containerização |
| `entradas/exp_D.csv` | 1.000.000 | 80% | Experimento D |
| `entradas/exp_F.csv` | 10.000 | 100% | Experimento F |

Um arquivo avulso pode ser gerado assim:

```sh
python3 geradores/gerar_logs.py --registros 1000 --erros 20 --semente 1 --saida meu.csv
```

## 3. Compilar e executar cada versão

A imagem já compila o `./pipeline` com `gcc -O2 -Wall -Wextra`. Para abrir um shell no container com as entradas e os resultados montados:

```sh
docker run --rm -it --cpus=1 \
    -v "$(pwd)/entradas:/app/entradas:ro" -v "$(pwd)/resultados:/app/resultados" \
    so2-grupo2
```

Dentro do container:

```sh
./pipeline tests/exemplo_enunciado.csv --versao seq
./pipeline tests/exemplo_enunciado.csv --versao pipe
./pipeline tests/exemplo_enunciado.csv --versao shm --capacidade 100
./pipeline entradas/exp_F.csv --versao shm --capacidade 100 --atraso-us 1000 --experimento F --repeticao 1
```

Cada execução acrescenta uma linha em `resultados/metricas.csv` (use `--sem-metricas` para não gravar).

## 4. Rodar a suíte de testes de validação

```sh
docker run --rm -v "$(pwd)/entradas:/app/entradas:ro" -v "$(pwd)/resultados:/app/resultados" \
    so2-grupo2 sh scripts/validar.sh
```

O script roda `seq`, `pipe` e `shm` sobre o exemplo do enunciado, os arquivos com 0% e 100% de erros, o arquivo de 1 registro e as entradas dos experimentos A–D. Ele compara cada saída com `diff` contra `tests/esperado/`, grava o resultado em `resultados/validacao.csv` e termina com código 0 só se tudo passar.

## 5. Reproduzir os experimentos

Antes de iniciar a bateria oficial, registre as especificações da máquina hospedeira em `resultados/ambiente.txt` (usadas na Seção 2 do relatório):

```sh
sh scripts/coletar_ambiente.sh
```

Para executar os Experimentos A–F (5 repetições por configuração em containers configurados com --cpus=2, totalizando 85 execuções gravadas em resultados/metricas.csv e logs em resultados/logs/):

./scripts/rodar_experimentos.sh

Para executar o experimento de containerização (Experimento C com memória compartilhada, --capacidade 100 e --atraso-us 0, repetido 5 vezes em --cpus=1 e 5 vezes em --cpus=2, coletando HostConfig.NanoCpus via docker inspect e amostras a cada 1 s via docker stats):

./scripts/rodar_containerizacao.sh

Os dados dessa etapa são salvos em resultados/containerizacao/metricas_cont.csv junto aos logs de inspeção e monitoramento. Caso queira rodar toda a suíte automatizada em sequência, utilize:

./scripts/rodar_tudo.sh

## 6. Gerar estatísticas, gráficos e relatório final

Com os CSVs preenchidos em resultados/, execute os scripts Python na seguinte ordem:

python3 scripts/estatisticas.py
python3 scripts/graficos.py
python3 scripts/gerar_relatorio.py
python3 scripts/montar_relatorio.py -o relatorio.pdf p1.pdf p2.pdf p3.pdf p4.pdf resultados/relatorio_pessoa5.pdf

Cada etapa produz os seguintes arquivos:

estatisticas.py: calcula média e desvio padrão amostral das 5 repetições, gerando resultados/estatisticas.csv (17 configurações dos Experimentos A–F) e resultados/estatisticas_containerizacao.csv (limites de 1 e 2 CPUs).

graficos.py: gera os gráficos comparativos em resultados/graficos/ (tempo_A_D.png, vazao_A_D.png, E_capacidade.png, F_tempos.png e containerizacao.png).

gerar_relatorio.py: consolida as tabelas e análises da Pessoa 5 em resultados/relatorio_pessoa5.pdf.

montar_relatorio.py: junta, na ordem dada, os PDFs das seções de cada integrante (os `.md` de `relatorio/` exportados para PDF e `resultados/relatorio_pessoa5.pdf`) no arquivo final relatorio.pdf.