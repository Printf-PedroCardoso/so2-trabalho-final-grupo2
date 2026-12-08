#!/usr/bin/env python3
# Autoria: Eduardo Souza Andrade (Pessoa 5)
"""Gera resultados/relatorio_pessoa5.pdf com as partes da Pessoa 5:
Secao 4 (Resultados), questoes de containerizacao (parte da Secao 5) e Secao 6 (Conclusao).
Todo numero vem dos CSVs; textos interpretativos automaticos estao marcados para revisao."""
import os
from xml.sax.saxutils import escape

import pandas as pd
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4, landscape
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import cm
from reportlab.platypus import Image, PageBreak, Paragraph, SimpleDocTemplate, Spacer, Table, TableStyle

from comum_p5 import CHAVES, agregar, carregar_container, carregar_metricas, colunas_metricas, ordenar, raiz

r = raiz()
G = os.path.join(r, "resultados", "graficos")
saida = os.path.join(r, "resultados", "relatorio_pessoa5.pdf")
df = carregar_metricas(r)
cols = colunas_metricas(df)
est = ordenar(agregar(df, CHAVES, cols))
cont = carregar_container(r)

ss = getSampleStyleSheet()
H1 = ParagraphStyle("H1", parent=ss["Heading1"], fontSize=16)
H2 = ParagraphStyle("H2", parent=ss["Heading2"], fontSize=12)
P = ParagraphStyle("P", parent=ss["BodyText"], fontSize=9.5, leading=13)
NOTA = ParagraphStyle("N", parent=P, textColor=colors.HexColor("#8a4b00"), backColor=colors.HexColor("#fff4e0"), borderPadding=3)
CEL = ParagraphStyle("C", parent=P, fontSize=7, leading=8.5)


def p(t, st=P):
    return Paragraph(t, st)


def ms(row, c, dec=4):
    m, s = row.get(f"{c}_media"), row.get(f"{c}_dp")
    if pd.isna(m):
        return "-"
    if c.startswith("msgs"):
        return f"{m:.0f}"
    sd = "-" if pd.isna(s) else f"{s:.2g}"
    return f"{m:.{dec}g} ± {sd}"


def tabela(rows, header, largura=None):
    t = Table([[Paragraph(str(x), CEL) for x in header]] + [[Paragraph(str(x), CEL) for x in l] for l in rows],
              colWidths=largura, repeatRows=1)
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#dde6f0")),
                           ("GRID", (0, 0), (-1, -1), 0.3, colors.grey), ("VALIGN", (0, 0), (-1, -1), "MIDDLE")]))
    return t


def figura(nome, larg=17 * cm):
    f = os.path.join(G, nome)
    if not os.path.exists(f):
        return []
    from PIL import Image as PI
    w, h = PI.open(f).size
    return [Image(f, width=larg, height=larg * h / w), Spacer(1, 6)]


DESC = {"A": "1.000 registros, 20% erros", "B": "100.000 registros, 20% erros", "C": "1.000.000 registros, 20% erros",
        "D": "1.000.000 registros, 80% erros", "E": "1.000.000 registros, 20% erros, shm com C = 10/100/1000",
        "F": "10.000 registros, 100% erros, atraso de 1000 us no P3"}

S = []
S += [p("Seção 4 – Resultados", H1),
      p("Tabelas com média ± desvio padrão amostral (n-1) das repetições válidas de cada configuração "
        "(execuções com falha foram descartadas e registradas em <i>resultados/falhas_execucao.csv</i>). "
        "Tempos em segundos; vazão em registros/s; <i>msgs_*</i> em unidades.")]
for e in sorted(est["experimento"].unique()):
    sub = est[est["experimento"] == e]
    S.append(p(f"Experimento {e} – {DESC.get(e, '')}", H2))
    mets = [c for c in cols if c in ("tempo_total_s", "vazao_reg_s") or c.startswith(("escrita", "leitura", "msgs"))]
    header = ["versão", "cap.", "atraso us", "n"] + mets
    S.append(tabela([[x["versao"], x["capacidade"], x["atraso_us"], int(x["n"])] + [ms(x, c) for c in mets]
                     for _, x in sub.iterrows()], header))
    S.append(Spacer(1, 6))

S.append(PageBreak())
S.append(p("Gráficos", H2))
for n, t in [("tempo_A_D.png", "Figura 1 – Tempo total, experimentos A–D."), ("vazao_A_D.png", "Figura 2 – Vazão, experimentos A–D."),
             ("E_capacidade.png", "Figura 3 – Experimento E: efeito da capacidade do buffer (shm)."),
             ("F_tempos.png", "Figura 4 – Experimento F: tempos de escrita/leitura (pipe × shm).")]:
    fg = figura(n, 15 * cm)
    if fg:
        S += fg + [p(t)]

# ---------------- Containerizacao ----------------
S.append(PageBreak())
S.append(p("Seção 5 (parte) – Questões de containerização", H1))
S.append(p("Configuração: Experimento C com memória compartilhada (1.000.000 registros, 20% de erros, C = 100), "
           "em containers com <b>--cpus=1</b> e <b>--cpus=2</b>, 5 repetições cada; "
           "<i>docker stats --no-stream</i> a cada 1 s e <i>HostConfig.NanoCpus</i> via <i>docker inspect</i> antes de cada rodada."))

def linha_cont(c):
    g = cont[cont["cpus"] == c]
    return g

q4 = []
resumo_rows = []
if not cont.empty:
    ec = agregar(cont, ["cpus"], [x for x in cont.columns if x not in CHAVES + ["cpus", "repeticao"]])
    for _, x in ec.iterrows():
        resumo_rows.append([f"--cpus={int(x['cpus'])}", int(x["n"]), ms(x, "tempo_total_s"),
                            ms(x, "tempo_container_s") if "tempo_container_s_media" in x else "-",
                            ms(x, "cpu_perc_medio") if "cpu_perc_medio_media" in x else "-",
                            ms(x, "cpu_perc_max") if "cpu_perc_max_media" in x else "-",
                            ms(x, "mem_max_mib") if "mem_max_mib_media" in x else "-",
                            ms(x, "amostras_validas") if "amostras_validas_media" in x else "-"])
    S.append(tabela(resumo_rows, ["limite", "n", "tempo_total_s", "tempo container (inspect) s",
                                  "CPU % médio (stats)", "CPU % máx (stats)", "mem. máx MiB", "amostras stats"]))
    S.append(Spacer(1, 6))
    S += figura("containerizacao.png", 17 * cm)
else:
    S.append(p("[Sem dados de containerização: execute scripts/rodar_containerizacao.sh]", NOTA))

S += [p("Q1. Qual subsistema do kernel Linux limita o uso de CPU dos containers?", H2),
      p("Os <b>cgroups</b> (control groups), por meio do controlador de CPU. O Docker traduz <i>--cpus=N</i> em uma cota do "
        "escalonador CFS: o grupo pode usar N × período de tempo de CPU por período (cgroup v2: arquivo <i>cpu.max</i>; "
        "cgroup v1: <i>cpu.cfs_quota_us</i> e <i>cpu.cfs_period_us</i>). No <i>docker inspect</i>, o valor aparece em "
        "<i>HostConfig.NanoCpus</i> (N × 10^9), registrado em <i>resultados/containerizacao/nanocpus.csv</i>."),
      p("Q2. Qual mecanismo garante que cada container enxergue uma árvore de processos isolada?", H2),
      p("Os <b>namespaces de PID</b> (<i>CLONE_NEWPID</i>). Dentro do container, o primeiro processo tem PID 1 e só "
        "enxerga seus descendentes; no host, os mesmos processos aparecem com outros PIDs."),
      p("Q3. Containers executam kernels próprios, como máquinas virtuais?", H2),
      p("<b>Não.</b> Containers são processos do host isolados por namespaces e limitados por cgroups; todos compartilham o "
        "<b>mesmo kernel</b> do host (<i>uname -r</i> dentro e fora do container retorna a mesma versão). Já uma máquina "
        "virtual roda um kernel de convidado completo sobre um hipervisor."),
      p("Q4. Como a mudança do limite de CPU afetou o tempo de execução e o consumo no docker stats?", H2)]

if not cont.empty and len(ec) == 2:
    a, b = ec.iloc[0], ec.iloc[1]
    t1, t2 = a["tempo_total_s_media"], b["tempo_total_s_media"]
    razao = t1 / t2 if t2 else float("nan")
    txt = (f"No Experimento C (shm), o tempo total médio foi <b>{t1:.3g} s</b> com --cpus=1 e <b>{t2:.3g} s</b> com --cpus=2 "
           f"(razão {razao:.2f}×; desvios em {ms(a, 'tempo_total_s')} e {ms(b, 'tempo_total_s')}). ")
    if razao > 1.05:
        txt += ("Com 1 CPU os três processos (P1, P2, P3) disputam a mesma cota e se revezam; com 2 CPUs podem executar "
                "em paralelo, o que reduz o tempo.")
    else:
        txt += ("Não houve ganho relevante ao dobrar a cota; o tempo de execução é limitado por outros fatores "
                "(espera nos semáforos entre estágios e o estágio mais lento do pipeline).")
    if "cpu_perc_max_media" in a and not pd.isna(a["cpu_perc_max_media"]):
        txt += (f" No <i>docker stats</i>, o CPU % máximo médio foi {a['cpu_perc_max_media']:.0f}% (limite 100%) e "
                f"{b['cpu_perc_max_media']:.0f}% (limite 200%); nessa métrica 100% equivale a 1 CPU. ")
        txt += (f"Amostras válidas por rodada: {a['amostras_validas_media']:.1f} e {b['amostras_validas_media']:.1f}.")
    S.append(p(txt))
    S.append(p("Interpretação gerada automaticamente a partir dos dados: revisar antes de entregar. Observação: o "
               "<i>docker stats --no-stream</i> leva cerca de 1–2 s por amostra e o Experimento C dura poucos segundos, "
               "então há poucas amostras por rodada; por isso o relatório também usa o tempo do container "
               "(StartedAt/FinishedAt do <i>docker inspect</i>) e o tempo medido pelo programa.", NOTA))
else:
    S.append(p("[Aguardando dados de containerização para preencher esta resposta.]", NOTA))

# ---------------- Conclusao ----------------
S.append(PageBreak())
S.append(p("Seção 6 – Conclusão", H1))
S.append(p("Os fatos abaixo foram extraídos automaticamente de <i>metricas.csv</i> (médias das repetições). "
           "Revisar e reescrever em texto corrido antes da entrega.", NOTA))
fatos = []
for e in ["A", "B", "C", "D"]:
    sub = est[est["experimento"] == e]
    if sub.empty:
        continue
    ordem = sub.sort_values("tempo_total_s_media")
    partes = ", ".join(f"{x['versao']} {x['tempo_total_s_media']:.3g} s" for _, x in ordem.iterrows())
    fatos.append(f"Experimento {e}: menor tempo total em <b>{ordem.iloc[0]['versao']}</b> (ordem crescente: {partes}).")
sub = est[(est["experimento"] == "E") & (est["versao"] == "shm")]
if not sub.empty:
    sub = sub.assign(_c=pd.to_numeric(sub["capacidade"])).sort_values("_c")
    fatos.append("Experimento E (shm): " + "; ".join(f"C={x['capacidade']}: {x['tempo_total_s_media']:.3g} s" for _, x in sub.iterrows()) + ".")
sub = est[est["experimento"] == "F"]
if not sub.empty:
    fatos.append("Experimento F (P3 lento): " + "; ".join(f"{x['versao']}: {x['tempo_total_s_media']:.3g} s" for _, x in sub.iterrows()) +
                 ". Com o último estágio lento, o tempo total tende ao tempo do estágio mais lento e P1/P2 passam o tempo bloqueados nas escritas.")
    e1 = [c for c in cols if c.startswith("escrita") and "p1" in c]
    if e1:
        for _, x in sub.iterrows():
            fatos.append(f"F/{x['versao']}: {e1[0]} = {x[e1[0] + '_media']:.3g} s de {x['tempo_total_s_media']:.3g} s totais "
                         f"({100 * x[e1[0] + '_media'] / x['tempo_total_s_media']:.0f}%).")
if resumo_rows:
    fatos.append("Containerização (C, shm): ver Seção 5; tempos por limite de CPU na tabela acima.")
for f in fatos:
    S.append(p("• " + f))
S += [p("Limitações técnicas a registrar (confirmar com as observações do grupo)", H2),
      p("• Pipes: buffer do kernel de 64 KiB por padrão; com consumidor lento, os produtores bloqueiam em <i>write()</i> (Experimento F)."),
      p("• Memória compartilhada: a sincronização é responsabilidade do programa (semáforos); capacidade C pequena aumenta bloqueios (Experimento E)."),
      p("• <i>docker stats</i> tem granularidade de ~1 s e é pouco representativo em execuções curtas; "
        "os valores absolutos dependem da máquina (ver Seção 2 – Ambiente)."),
      p("• Os tempos refletem uma máquina e um limite de CPU específicos (--cpus=" +
        os.environ.get("CPUS_PRINCIPAL", "2") + " nos experimentos A–F).")]

doc = SimpleDocTemplate(saida, pagesize=landscape(A4), leftMargin=1.5 * cm, rightMargin=1.5 * cm, topMargin=1.5 * cm, bottomMargin=1.5 * cm,
                        title="Relatório – Grupo 2 – Partes da Pessoa 5")
doc.build(S, onFirstPage=lambda c, d: None,
          onLaterPages=lambda c, d: (c.setFont("Helvetica", 8), c.drawRightString(landscape(A4)[0] - 1.5 * cm, 0.8 * cm, f"pág. {d.page}")))
print("gerado", saida)
