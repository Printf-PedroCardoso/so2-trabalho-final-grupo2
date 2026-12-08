#!/usr/bin/env bash
# Autoria: Eduardo Souza Andrade (Pessoa 5)
# config.sh - configuracao comum da Pessoa 5 (scripts de automacao)
# Tudo pode ser sobrescrito por variavel de ambiente, ex.: CPUS_PRINCIPAL=1 ./scripts/rodar_experimentos.sh

RAIZ="${RAIZ:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
RES="$RAIZ/resultados"
METRICAS="$RES/metricas.csv"
FALHAS="$RES/falhas_execucao.csv"

IMAGEM="${IMAGEM:-so2-grupo2:latest}"   # imagem Docker do grupo (Pessoa 4)
BIN="${BIN:-/app/pipeline}"             # caminho do binario DENTRO da imagem
CPUS_PRINCIPAL="${CPUS_PRINCIPAL:-2}"   # limite de CPU dos experimentos A-F (o enunciado do Grupo 2 nao fixa; registrar no relatorio)
REPS="${REPS:-5}"
MAX_TENT="${MAX_TENT:-3}"
EXPS="${EXPS:-A B C D E F}"

# Flags que o programa aceita para preencher as colunas experimento/repeticao
# de metricas.csv. CONFIRMAR COM A PESSOA 1; deixe vazio para nao passar.
FLAG_EXP="${FLAG_EXP:---experimento}"
FLAG_REP="${FLAG_REP:---repeticao}"

# Arquivo de entrada de cada experimento (Pessoa 4 gera em entradas/)
# O Experimento E usa a mesma entrada do C (README: exp_C.csv "Experimentos C e E")
nome_entrada() { case "$1" in E) echo "entradas/exp_C.csv";; *) echo "entradas/exp_$1.csv";; esac; }

# Matriz de experimentos: "EXP VERSAO CAPACIDADE ATRASO_US"  (tabelas do enunciado)
matriz() {
  local e
  for e in A B C D; do
    echo "$e seq 100 0"; echo "$e pipe 100 0"; echo "$e shm 100 0"
  done
  echo "E shm 10 0"; echo "E shm 100 0"; echo "E shm 1000 0"
  echo "F pipe 100 1000"; echo "F shm 100 1000"
}

# linhas esperadas apos 1 execucao: a 1a execucao tambem cria o cabecalho (+1)
esperado_depois() { if [ "$1" -eq 0 ]; then echo 2; else echo $(( $1 + 1 )); fi; }

linhas() { [ -f "$1" ] && wc -l < "$1" || echo 0; }

registrar_falha() { # exp versao cap atraso rep tentativa motivo
  [ -f "$FALHAS" ] || echo "timestamp,experimento,versao,capacidade,atraso_us,repeticao,tentativa,motivo" > "$FALHAS"
  echo "$(date +%s%3N),$1,$2,$3,$4,$5,$6,$7" >> "$FALHAS"
}

truncar_metricas() { # volta metricas.csv para N linhas (descarta execucao com falha)
  head -n "$1" "$METRICAS" > "$METRICAS.tmp" && mv "$METRICAS.tmp" "$METRICAS"
}

verificar_saida() { # exp arquivo_saida -> imprime motivo se divergente; cria referencia na 1a vez
  local ref="$RES/logs/ref_$1.txt"
  if [ -f "$ref" ]; then
    cmp -s "$ref" "$2" || echo "saida_divergente_da_referencia"
  else
    cp "$2" "$ref"
  fi
}
