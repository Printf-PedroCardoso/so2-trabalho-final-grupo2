#!/usr/bin/env bash
# Autoria: Eduardo Souza Andrade (Pessoa 5)
# Pipeline completo da Pessoa 5: experimentos -> containerizacao -> estatisticas -> graficos -> PDF
set -eu
D="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
"$D/rodar_experimentos.sh"
"$D/rodar_containerizacao.sh"
python3 "$D/estatisticas.py"
python3 "$D/graficos.py"
python3 "$D/gerar_relatorio.py"
