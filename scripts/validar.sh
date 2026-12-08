#!/bin/sh
# Autoria: Adriano Faleiro Gregório (Pessoa 4)
# Suite de validacao do Grupo 2 (exigida pelo enunciado).
#
# Roda ./pipeline nas versoes seq, pipe e shm sobre cada entrada abaixo e
# compara a saida com `diff` contra tests/esperado/<nome>.txt:
#
#   exemplo_enunciado  exemplo de 6 registros do enunciado (saida escrita a mao)
#   zero_erros         1.000 registros, 0% de erros
#   cem_erros          1.000 registros, 100% de erros
#   um_registro        arquivo com 1 registro
#   exp_A .. exp_D     entradas dos experimentos A a D (pasta entradas/)
#
# As saidas esperadas vem de geradores/referencia.py, que calcula o
# resultado sem usar o codigo C. Cada linha do resultado vai para
# resultados/validacao.csv (teste,versao,resultado,detalhe).
#
# Codigo de saida: 0 se todos os testes passaram, 1 se algum falhou.
#
# Uso (na raiz do projeto, em Linux ou no container):
#   sh scripts/validar.sh

set -u

BIN=./pipeline
ESPERADO=tests/esperado
SAIDA_CSV=resultados/validacao.csv
LIMITE_S=300            # tempo maximo por execucao, para nao travar a suite

if [ ! -x "$BIN" ]; then
    echo "Compilando ($BIN nao encontrado)..."
    make >/dev/null || { echo "ERRO: make falhou" >&2; exit 1; }
fi

mkdir -p resultados
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT INT TERM

echo "teste,versao,resultado,detalhe" > "$SAIDA_CSV"
total=0
falhas=0

registrar() {   # teste versao resultado detalhe
    echo "$1,$2,$3,$4" >> "$SAIDA_CSV"
    printf '%-18s %-5s %s%s\n' "$1" "$2" "$3" "${4:+ ($4)}"
}

# validar NOME ENTRADA
validar() {
    nome=$1
    entrada=$2
    esperado="$ESPERADO/$nome.txt"

    if [ ! -f "$entrada" ] || [ ! -f "$esperado" ]; then
        for v in seq pipe shm; do
            total=$((total + 1)); falhas=$((falhas + 1))
            registrar "$nome" "$v" FALHA "entrada ou saida esperada ausente; rode geradores/gerar_entradas.sh"
        done
        return
    fi

    for v in seq pipe shm; do
        total=$((total + 1))
        out="$TMP/$nome.$v.out"
        timeout "$LIMITE_S" "$BIN" "$entrada" --versao "$v" --sem-metricas \
            > "$out" 2> "$TMP/$nome.$v.err"
        rc=$?
        if [ "$rc" -eq 124 ]; then
            falhas=$((falhas + 1))
            registrar "$nome" "$v" FALHA "travou: passou de ${LIMITE_S}s"
        elif [ "$rc" -ne 0 ]; then
            falhas=$((falhas + 1))
            registrar "$nome" "$v" FALHA "codigo de saida $rc"
        elif diff "$esperado" "$out" > "$TMP/$nome.$v.diff"; then
            registrar "$nome" "$v" OK ""
        else
            falhas=$((falhas + 1))
            registrar "$nome" "$v" FALHA "saida difere do esperado"
            sed 's/^/    /' "$TMP/$nome.$v.diff" | head -20
        fi
    done
}

validar exemplo_enunciado tests/exemplo_enunciado.csv
validar zero_erros        tests/zero_erros.csv
validar cem_erros         tests/cem_erros.csv
validar um_registro       tests/um_registro.csv
for e in A B C D; do
    validar "exp_$e" "entradas/exp_$e.csv"
done

echo
echo "$((total - falhas))/$total execucoes OK. Detalhes em $SAIDA_CSV."
[ "$falhas" -eq 0 ]
