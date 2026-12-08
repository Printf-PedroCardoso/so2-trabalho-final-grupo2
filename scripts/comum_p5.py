# Autoria: Eduardo Souza Andrade (Pessoa 5)
"""Funcoes comuns da Pessoa 5: leitura dos CSVs, estatisticas (media e desvio amostral)."""
import os
import re
from datetime import datetime

import pandas as pd

CHAVES = ["experimento", "versao", "capacidade", "atraso_us"]
ORDEM_VERSAO = {"seq": 0, "pipe": 1, "shm": 2}


def raiz():
    return os.environ.get("RAIZ", os.path.abspath(os.path.join(os.path.dirname(__file__), "..")))


def carregar_metricas(r):
    """Le resultados/metricas.csv: chaves como texto, demais colunas numericas."""
    df = pd.read_csv(os.path.join(r, "resultados", "metricas.csv"), dtype=str)
    for c in df.columns:
        if c in CHAVES:
            df[c] = df[c].fillna("").str.strip()
        else:
            df[c] = pd.to_numeric(df[c], errors="coerce")
    return df


def colunas_metricas(df):
    return [c for c in df.columns if c not in CHAVES and c != "repeticao"]


def agregar(df, chaves, cols):
    """Media, desvio padrao amostral (ddof=1) e n por grupo."""
    g = df.groupby(chaves, dropna=False, sort=False)
    out = g[cols].mean().add_suffix("_media")
    out = out.join(g[cols].std(ddof=1).add_suffix("_dp"))
    out["n"] = g.size()
    out = out.reset_index()
    return out


def ordenar(df):
    if "versao" in df.columns:
        df = df.assign(
            _v=df["versao"].map(ORDEM_VERSAO).fillna(9),
            _c=pd.to_numeric(df.get("capacidade", ""), errors="coerce").fillna(-1),
        )
        sort = [c for c in ["experimento", "_v", "_c"] if c in df.columns]
        df = df.sort_values(sort).drop(columns=["_v", "_c"])
    return df.reset_index(drop=True)


def _num(s):
    m = re.search(r"[-+]?\d*\.?\d+", s)
    return float(m.group()) if m else float("nan")


def _mib(s):
    """'12.5MiB / 512MiB' -> 12.5 (MiB)."""
    p = s.split("/")[0].strip()
    v = _num(p)
    if "GiB" in p:
        v *= 1024
    elif "KiB" in p or "kB" in p:
        v /= 1024
    elif "MiB" not in p and "MB" not in p:
        v /= 1024 * 1024
    return v


def carregar_docker_stats(r):
    """Resume docker stats por (cpus, repeticao): amostras, cpu medio/max (%), mem max (MiB)."""
    d = os.path.join(r, "resultados", "containerizacao")
    linhas = []
    if not os.path.isdir(d):
        return pd.DataFrame()
    for f in sorted(os.listdir(d)):
        m = re.match(r"docker_stats_cpus(\d+)_rep(\d+)\.csv", f)
        if not m:
            continue
        s = pd.read_csv(os.path.join(d, f), sep=";", dtype=str)
        if s.empty:
            amostras = pd.DataFrame({"cpu": [], "mem": []})
        else:
            amostras = pd.DataFrame({"cpu": s["cpu_perc"].map(_num), "mem": s["mem_usage"].map(_mib)})
        # descarta amostras 0%/0MiB de container ja encerrado
        validas = amostras[(amostras["cpu"] > 0) | (amostras["mem"] > 0)]
        linhas.append({
            "cpus": int(m.group(1)), "repeticao": int(m.group(2)),
            "amostras_validas": len(validas),
            "cpu_perc_medio": validas["cpu"].mean() if len(validas) else float("nan"),
            "cpu_perc_max": validas["cpu"].max() if len(validas) else float("nan"),
            "mem_max_mib": validas["mem"].max() if len(validas) else float("nan"),
        })
    return pd.DataFrame(linhas)


def _ts(s):
    s = s.strip()
    m = re.match(r"(.*\.\d{1,6})\d*Z$", s)
    s = (m.group(1) if m else s.rstrip("Z")) + "+00:00"
    return datetime.fromisoformat(s)


def carregar_container(r):
    """metricas_cont.csv + tempo de parede do container (inspect) + docker stats."""
    d = os.path.join(r, "resultados", "containerizacao")
    p = os.path.join(d, "metricas_cont.csv")
    if not os.path.exists(p):
        return pd.DataFrame()
    m = pd.read_csv(p, dtype=str)
    for c in m.columns:
        if c not in CHAVES:
            m[c] = pd.to_numeric(m[c], errors="coerce")
    t = pd.read_csv(os.path.join(d, "tempos_container.csv"), dtype=str)
    t["tempo_container_s"] = [(_ts(b) - _ts(a)).total_seconds() for a, b in zip(t["started_at"], t["finished_at"])]
    t["cpus"] = pd.to_numeric(t["cpus"])
    t["repeticao"] = pd.to_numeric(t["repeticao"])
    m = m.merge(t[["cpus", "repeticao", "tempo_container_s"]], on=["cpus", "repeticao"], how="left")
    st = carregar_docker_stats(r)
    if not st.empty:
        m = m.merge(st, on=["cpus", "repeticao"], how="left")
    return m
