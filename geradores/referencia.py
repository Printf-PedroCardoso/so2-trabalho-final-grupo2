#!/usr/bin/env python3
# Autoria: Adriano Faleiro Gregório (Pessoa 4)
"""Calcula a saida esperada do pipeline para um CSV de entrada.

E uma implementacao independente do codigo C, usada como oraculo nos
testes de validacao: o resultado de seq, pipe e shm precisa ser identico
(diff) ao que este script imprime. O formato segue o enunciado:

    Total de registros: 6
    Registros sem erro: 3
    Registros com erro: 3

    Status 403: 1
    Status 500: 2

    Tempo médio de resposta dos erros: 93.33 ms

Sem nenhum erro, a lista de status some e a ultima linha vira
"Tempo médio de resposta dos erros: não aplicável".

Uso:
    python3 geradores/referencia.py ENTRADA.csv [--saida ARQ]
"""

import argparse
import sys
from collections import Counter


def calcular(caminho):
    total = 0
    sem_erro = 0
    por_status = Counter()
    soma_tempo_erros = 0
    with open(caminho, encoding="utf-8", newline="") as f:
        next(f)  # cabecalho
        for linha in f:
            linha = linha.strip()
            if not linha:
                continue
            _id, _servico, status, tempo = linha.split(",")
            status = int(status)
            total += 1
            if status >= 400:
                por_status[status] += 1
                soma_tempo_erros += int(tempo)
            else:
                sem_erro += 1

    com_erro = total - sem_erro
    saida = [
        f"Total de registros: {total}",
        f"Registros sem erro: {sem_erro}",
        f"Registros com erro: {com_erro}",
    ]
    if com_erro > 0:
        saida.append("")
        for status in sorted(por_status):
            saida.append(f"Status {status}: {por_status[status]}")
        saida.append("")
        saida.append(f"Tempo médio de resposta dos erros: "
                     f"{soma_tempo_erros / com_erro:.2f} ms")
    else:
        saida.append("")
        saida.append("Tempo médio de resposta dos erros: não aplicável")
    return "\n".join(saida) + "\n"


def main():
    ap = argparse.ArgumentParser(description="Saida esperada do pipeline.")
    ap.add_argument("entrada")
    ap.add_argument("--saida", default="-")
    a = ap.parse_args()
    texto = calcular(a.entrada)
    if a.saida == "-":
        sys.stdout.buffer.write(texto.encode("utf-8"))
    else:
        with open(a.saida, "w", encoding="utf-8", newline="\n") as f:
            f.write(texto)


if __name__ == "__main__":
    main()
