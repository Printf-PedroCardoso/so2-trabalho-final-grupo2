#!/usr/bin/env bash
# Autoria: Eduardo Souza Andrade (Pessoa 5)
# Executa os Experimentos A-F, REPS repeticoes cada, sempre dentro de Docker.
# Falhas sao descartadas, registradas em resultados/falhas_execucao.csv e repetidas.
set -u
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
mkdir -p "$RES/logs"

docker image inspect "$IMAGEM" >/dev/null 2>&1 || { echo "Imagem $IMAGEM nao encontrada (docker build/pull primeiro)"; exit 1; }

executar_uma() { # exp versao cap atraso rep
  local exp=$1 ver=$2 cap=$3 atr=$4 rep=$5 tent=0
  local saida="$RES/logs/saida_${exp}_${ver}_c${cap}_r${rep}.txt"
  while [ "$tent" -lt "$MAX_TENT" ]; do
    tent=$((tent+1))
    local antes; antes=$(linhas "$METRICAS")
    docker run --rm --cpus="$CPUS_PRINCIPAL" \
      -v "$RAIZ/entradas:/app/entradas:ro" -v "$RES:/app/resultados" -w /app \
      "$IMAGEM" "$BIN" "$(nome_entrada "$exp")" --versao "$ver" \
      --capacidade "$cap" --atraso-us "$atr" \
      ${FLAG_EXP:+$FLAG_EXP "$exp"} ${FLAG_REP:+$FLAG_REP "$rep"} \
      > "$saida" 2> "$saida.err" < /dev/null
    local rc=$? depois motivo=""
    depois=$(linhas "$METRICAS")
    if [ "$rc" -ne 0 ]; then motivo="codigo_saida_$rc"
    elif [ "$depois" -ne "$(esperado_depois "$antes")" ]; then motivo="metricas_nao_registradas"
    else motivo=$(verificar_saida "$exp" "$saida"); fi
    if [ -z "$motivo" ]; then return 0; fi
    echo "  FALHA ($motivo) exp=$exp ver=$ver cap=$cap rep=$rep tentativa=$tent"
    registrar_falha "$exp" "$ver" "$cap" "$atr" "$rep" "$tent" "$motivo"
    [ -f "$METRICAS" ] && [ "$depois" -gt "$antes" ] && truncar_metricas "$antes"
  done
  return 1
}

for exp in $EXPS; do
  echo "== Experimento $exp =="
  for rep in $(seq 1 "$REPS"); do   # repeticao no laco externo: reduz vies de deriva da maquina
    matriz | while read -r e ver cap atr; do
      [ "$e" = "$exp" ] || continue
      echo "  rep=$rep $ver cap=$cap atraso=$atr"
      executar_uma "$e" "$ver" "$cap" "$atr" "$rep" || echo "  ABANDONADA apos $MAX_TENT tentativas"
    done
  done
done
echo "Pronto: $METRICAS"
