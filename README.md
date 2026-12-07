# SO II — Trabalho final, Grupo 2: comunicação entre processos

Pipeline de 3 processos (leitor → filtro → contador) que processa um log CSV de servidor web, em três versões: sequencial, com pipes e com memória compartilhada.

## Integrantes

- Matheus Alves da Costa
- Eduardo de Souza Andrade
- Pedro Cardoso da Mata
- Adriano Faleiro Gregorio
- Nicole Gomes Yssob

## Estrutura

| Caminho | Conteúdo |
| --- | --- |
| `src/` | Código-fonte em C (`./pipeline`) |
| `geradores/` | `gerar_logs.py` (gerador de CSV), `referencia.py` (saída esperada, sem usar o C) e `gerar_entradas.sh` (gera tudo de uma vez) |
| `entradas/` | Entradas dos experimentos A–F, geradas uma única vez |
| `tests/` | Entradas dos testes de validação e saídas esperadas em `tests/esperado/` |
| `scripts/` | `validar.sh` (testes com `diff`), `coletar_ambiente.sh` e os scripts de experimentos e gráficos |
| `resultados/` | CSVs produzidos (`metricas.csv`, `validacao.csv`, `ambiente.txt`, ...) |
| `Dockerfile` | Imagem usada em todos os testes e experimentos |
| `relatorio/` | Partes do relatório escritas por cada integrante |

Todos os comandos abaixo rodam na raiz do projeto. No Windows, use o PowerShell com o Docker Desktop ligado, troque `"$(pwd)"` por `"${PWD}"` e junte numa linha só os comandos quebrados com `\`.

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

Responsabilidade da pessoa 5 (`scripts/` de automação, 5 repetições por configuração, experimento de containerização com `--cpus=1` e `--cpus=2`).

Para registrar o ambiente usado (seção 2 do relatório), rode no host onde os experimentos forem executados:

```sh
sh scripts/coletar_ambiente.sh
```

## 6. Gerar os gráficos

Responsabilidade da pessoa 5, a partir de `resultados/`.
