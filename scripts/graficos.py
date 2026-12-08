#!/usr/bin/env python3
# Autoria: Eduardo Souza Andrade (Pessoa 5)
"""Graficos (PNG) em resultados/graficos/ a partir de metricas.csv e da containerizacao."""
import os

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

from comum_p5 import CHAVES, agregar, carregar_container, carregar_metricas, colunas_metricas, ordenar, raiz

r = raiz()
G = os.path.join(r, "resultados", "graficos")
os.makedirs(G, exist_ok=True)
df = carregar_metricas(r)
est = ordenar(agregar(df, CHAVES, colunas_metricas(df)))
COR = {"seq": "#7f7f7f", "pipe": "#1f77b4", "shm": "#ff7f0e"}


def salvar(fig, nome):
    fig.tight_layout()
    fig.savefig(os.path.join(G, nome), dpi=150)
    plt.close(fig)
    print("gerado", nome)


def barras_por_experimento(col, titulo, ylabel, nome, exps):
    sub = est[est["experimento"].isin(exps)]
    if sub.empty or f"{col}_media" not in sub:
        return
    fig, ax = plt.subplots(figsize=(7, 4))
    vs = [v for v in ["seq", "pipe", "shm"] if v in set(sub["versao"])]
    w = 0.8 / max(len(vs), 1)
    for i, v in enumerate(vs):
        s = sub[sub["versao"] == v]
        x = [exps.index(e) + i * w for e in s["experimento"]]
        ax.bar(x, s[f"{col}_media"], w, yerr=s[f"{col}_dp"].fillna(0), capsize=3, label=v, color=COR[v])
    ax.set_xticks([k + w * (len(vs) - 1) / 2 for k in range(len(exps))])
    ax.set_xticklabels(exps)
    ax.set_xlabel("Experimento"); ax.set_ylabel(ylabel); ax.set_title(titulo)
    ax.set_yscale("log"); ax.legend()
    salvar(fig, nome)


barras_por_experimento("tempo_total_s", "Tempo total (média ± dp, escala log)", "s", "tempo_A_D.png", ["A", "B", "C", "D"])
barras_por_experimento("vazao_reg_s", "Vazão (média ± dp, escala log)", "registros/s", "vazao_A_D.png", ["A", "B", "C", "D"])

# Experimento E: efeito da capacidade do buffer (shm)
e = est[(est["experimento"] == "E") & (est["versao"] == "shm")].copy()
if not e.empty:
    e["cap"] = pd.to_numeric(e["capacidade"])
    e = e.sort_values("cap")
    esc = [c[:-6] for c in e.columns if c.endswith("_media") and c.startswith("escrita")]
    lei = [c[:-6] for c in e.columns if c.endswith("_media") and c.startswith("leitura")]
    fig, ax = plt.subplots(1, 2, figsize=(10, 4))
    ax[0].errorbar(e["cap"], e["tempo_total_s_media"], yerr=e["tempo_total_s_dp"].fillna(0), marker="o", capsize=3)
    ax[0].set_xscale("log"); ax[0].set_xlabel("Capacidade C (mensagens)"); ax[0].set_ylabel("s"); ax[0].set_title("E: tempo total x capacidade")
    for c in esc + lei:
        ax[1].errorbar(e["cap"], e[f"{c}_media"], yerr=e[f"{c}_dp"].fillna(0), marker="o", capsize=2, label=c)
    ax[1].set_xscale("log"); ax[1].set_xlabel("Capacidade C (mensagens)"); ax[1].set_ylabel("s acumulados"); ax[1].set_title("E: tempos de escrita/leitura")
    ax[1].legend(fontsize=7)
    salvar(fig, "E_capacidade.png")

# Experimento F: onde os processos passam o tempo
f = est[est["experimento"] == "F"]
if not f.empty:
    cols = [c[:-6] for c in f.columns if c.endswith("_media") and (c.startswith("escrita") or c.startswith("leitura"))]
    cols.append("tempo_total_s")
    fig, ax = plt.subplots(figsize=(9, 4))
    vs = list(f["versao"]); w = 0.8 / max(len(vs), 1)
    for i, (_, row) in enumerate(f.iterrows()):
        ax.bar(np.arange(len(cols)) + i * w, [row[f"{c}_media"] for c in cols], w,
               yerr=[0 if pd.isna(row[f"{c}_dp"]) else row[f"{c}_dp"] for c in cols],
               capsize=3, label=row["versao"], color=COR[row["versao"]])
    ax.set_xticks(np.arange(len(cols)) + w * (len(vs) - 1) / 2)
    ax.set_xticklabels(cols, rotation=30, ha="right", fontsize=8)
    ax.set_ylabel("s"); ax.set_title("F (P3 lento, 1000 µs/registro): onde o tempo é gasto"); ax.legend()
    salvar(fig, "F_tempos.png")

# Containerizacao
c = carregar_container(r)
if not c.empty:
    cols = [("tempo_total_s", "tempo_total_s (programa)"), ("tempo_container_s", "tempo do container (inspect)"),
            ("cpu_perc_medio", "docker stats: CPU % médio"), ("cpu_perc_max", "docker stats: CPU % máx.")]
    cols = [(k, t) for k, t in cols if k in c.columns]
    fig, ax = plt.subplots(1, len(cols), figsize=(4 * len(cols), 3.8))
    ax = np.atleast_1d(ax)
    for a, (k, t) in zip(ax, cols):
        g = c.groupby("cpus")[k]
        m, s = g.mean(), g.std(ddof=1).fillna(0)
        a.bar([f"--cpus={int(x)}" for x in m.index], m.values, yerr=s.values, capsize=4, color=["#2ca02c", "#9467bd"][: len(m)])
        a.set_title(t, fontsize=9)
    salvar(fig, "containerizacao.png")
