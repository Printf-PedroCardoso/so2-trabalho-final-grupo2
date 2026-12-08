#!/usr/bin/env python3
# Autoria: Eduardo Souza Andrade (Pessoa 5)
"""Junta os PDFs das secoes de cada pessoa, na ordem dada, em relatorio.pdf.
Uso: python3 scripts/montar_relatorio.py -o relatorio.pdf p1.pdf p2.pdf p3.pdf p4.pdf resultados/relatorio_pessoa5.pdf"""
import argparse
from pypdf import PdfReader, PdfWriter

ap = argparse.ArgumentParser()
ap.add_argument("-o", "--saida", default="relatorio.pdf")
ap.add_argument("partes", nargs="+")
a = ap.parse_args()
w = PdfWriter()
for f in a.partes:
    for pg in PdfReader(f).pages:
        w.add_page(pg)
with open(a.saida, "wb") as o:
    w.write(o)
print("gerado", a.saida)
