#!/usr/bin/env python3
# Autoria: Adriano Faleiro Gregório (Pessoa 4)
"""Gera um CSV de log de servidor web para o pipeline do Grupo 2.

Formato (igual ao enunciado):
    id,servico,status,tempo_resposta_ms

Regras do enunciado:
  - servico sorteado entre login, pagamento e consulta;
  - requisicao sem erro recebe status 200;
  - requisicao com erro recebe status sorteado entre 400, 403, 404, 500 e 503;
  - tempo de resposta sorteado entre 5 e 300 ms (inclusive).

O percentual de erros e exato: com --registros 1000 --erros 20 saem
exatamente 200 linhas com erro, em posicoes sorteadas. A semente fixa
(--semente) faz o mesmo comando gerar sempre o mesmo arquivo.

Uso:
    python3 geradores/gerar_logs.py --registros N --erros P [--semente S] [--saida ARQ]
"""

import argparse
import random
import sys

SERVICOS = ("login", "pagamento", "consulta")
STATUS_ERRO = (400, 403, 404, 500, 503)
TEMPO_MIN_MS = 5
TEMPO_MAX_MS = 300


def parse_args():
    ap = argparse.ArgumentParser(description="Gerador de logs CSV (Grupo 2).")
    ap.add_argument("--registros", type=int, required=True,
                    help="quantidade de linhas de dados (>= 0)")
    ap.add_argument("--erros", type=float, required=True,
                    help="percentual de requisicoes com erro (0 a 100)")
    ap.add_argument("--semente", type=int, default=2026,
                    help="semente do gerador aleatorio (padrao: 2026)")
    ap.add_argument("--saida", default="-",
                    help="arquivo de saida (padrao: stdout)")
    a = ap.parse_args()
    if a.registros < 0:
        ap.error("--registros deve ser >= 0")
    if not 0 <= a.erros <= 100:
        ap.error("--erros deve estar entre 0 e 100")
    return a


def gerar(registros, erros_pct, semente, out):
    rng = random.Random(semente)
    total_erros = round(registros * erros_pct / 100)
    # Posicoes (0-based) que terao erro, sorteadas sem repeticao.
    com_erro = set(rng.sample(range(registros), total_erros))

    out.write("id,servico,status,tempo_resposta_ms\n")
    linhas = []
    for i in range(registros):
        servico = rng.choice(SERVICOS)
        status = rng.choice(STATUS_ERRO) if i in com_erro else 200
        tempo = rng.randint(TEMPO_MIN_MS, TEMPO_MAX_MS)
        linhas.append(f"{i + 1},{servico},{status},{tempo}\n")
        if len(linhas) >= 65536:
            out.write("".join(linhas))
            linhas.clear()
    out.write("".join(linhas))
    return total_erros


def main():
    a = parse_args()
    if a.saida == "-":
        n_err = gerar(a.registros, a.erros, a.semente, sys.stdout)
    else:
        # newline="\n" garante LF mesmo se o script rodar no Windows.
        with open(a.saida, "w", encoding="ascii", newline="\n") as f:
            n_err = gerar(a.registros, a.erros, a.semente, f)
    print(f"{a.saida}: {a.registros} registros, {n_err} com erro "
          f"(semente {a.semente})", file=sys.stderr)


if __name__ == "__main__":
    main()
