#!/bin/sh
# Autoria: Adriano Faleiro Gregório (Pessoa 4)
# Gera, uma unica vez, todas as entradas dos experimentos e dos testes.
#
#   entradas/exp_A.csv    1.000 registros, 20% de erros   (experimento A)
#   entradas/exp_B.csv  100.000 registros, 20% de erros   (experimento B)
#   entradas/exp_C.csv 1.000.000 registros, 20% de erros  (experimentos C e E)
#   entradas/exp_D.csv 1.000.000 registros, 80% de erros  (experimento D)
#   entradas/exp_F.csv   10.000 registros, 100% de erros  (experimento F)
#
#   tests/zero_erros.csv   1.000 registros, 0% de erros
#   tests/cem_erros.csv    1.000 registros, 100% de erros
#   tests/um_registro.csv  1 registro (com erro)
#   tests/esperado/*.txt   saida esperada de cada teste, calculada por
#                          geradores/referencia.py (independente do C)
#
# O experimento E usa o mesmo arquivo do C (mesmos parametros), assim a
# unica variavel entre eles e a capacidade do buffer.
#
# Arquivos que ja existem NAO sao sobrescritos, para que todas as
# repeticoes usem exatamente as mesmas entradas. Use --forcar para gerar
# de novo (as sementes sao fixas, entao o conteudo sai igual).
#
# Uso (na raiz do projeto): sh geradores/gerar_entradas.sh [--forcar]

set -eu

FORCAR=0
[ "${1:-}" = "--forcar" ] && FORCAR=1

if command -v python3 >/dev/null 2>&1; then PY=python3; else PY=python; fi
GERADOR=geradores/gerar_logs.py
REF=geradores/referencia.py

mkdir -p entradas tests/esperado

# gerar ARQUIVO REGISTROS ERROS SEMENTE
gerar() {
    if [ -f "$1" ] && [ "$FORCAR" -eq 0 ]; then
        echo "ja existe, mantido: $1"
    else
        "$PY" "$GERADOR" --registros "$2" --erros "$3" --semente "$4" --saida "$1"
    fi
}

# esperado ENTRADA NOME
esperado() {
    "$PY" "$REF" "$1" --saida "tests/esperado/$2.txt"
}

# Entradas dos experimentos (sementes diferentes para cada arquivo)
gerar entradas/exp_A.csv    1000  20 101
gerar entradas/exp_B.csv  100000  20 102
gerar entradas/exp_C.csv 1000000  20 103
gerar entradas/exp_D.csv 1000000  80 104
gerar entradas/exp_F.csv   10000 100 106

# Casos de borda da validacao
gerar tests/zero_erros.csv  1000   0 201
gerar tests/cem_erros.csv   1000 100 202
gerar tests/um_registro.csv    1 100 203

# Saidas esperadas (o exemplo do enunciado ja tem a sua, escrita a mao)
cp tests/exemplo_enunciado.esperado.txt tests/esperado/exemplo_enunciado.txt
esperado tests/zero_erros.csv  zero_erros
esperado tests/cem_erros.csv   cem_erros
esperado tests/um_registro.csv um_registro
for e in A B C D; do
    esperado "entradas/exp_$e.csv" "exp_$e"
done

# Confere o oraculo contra a saida escrita a mao no enunciado
"$PY" "$REF" tests/exemplo_enunciado.csv | diff tests/exemplo_enunciado.esperado.txt - \
    || { echo "ERRO: referencia.py nao reproduz o exemplo do enunciado" >&2; exit 1; }

echo "Entradas e saidas esperadas prontas."
