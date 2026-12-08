#!/usr/bin/env python3
# Autoria: Eduardo Souza Andrade (Pessoa 5)
"""Gera resultados/estatisticas.csv (A-F) e estatisticas_containerizacao.csv (media e dp amostral)."""
import os

from comum_p5 import (CHAVES, agregar, carregar_container, carregar_metricas,
                      colunas_metricas, ordenar, raiz)

r = raiz()
df = carregar_metricas(r)
est = ordenar(agregar(df, CHAVES, colunas_metricas(df)))
est.to_csv(os.path.join(r, "resultados", "estatisticas.csv"), index=False)
print(f"estatisticas.csv: {len(est)} configuracoes")

c = carregar_container(r)
if not c.empty:
    cols = [x for x in c.columns if x not in CHAVES + ["cpus", "repeticao"]]
    ec = agregar(c, ["cpus"], cols)
    ec.to_csv(os.path.join(r, "resultados", "estatisticas_containerizacao.csv"), index=False)
    print(f"estatisticas_containerizacao.csv: {len(ec)} limites de CPU")
else:
    print("sem dados de containerizacao (rode rodar_containerizacao.sh)")
