#!/usr/bin/env bash
# Autoria: Eduardo Souza Andrade (Pessoa 5)
# Experimento de Containerizacao (Grupo 2): Experimento C com memoria compartilhada,
# --cpus=1 e --cpus=2, REPS repeticoes cada. Em cada rodada:
#   - salva HostConfig.NanoCpus (docker inspect) ANTES de iniciar;
#   - captura docker stats --no-stream a cada 1 s enquanto o container roda.
# As linhas de metricas dessas rodadas vao para resultados/containerizacao/metricas_cont.csv
# (e saem de metricas.csv para nao misturar com o Experimento C normal).
set -u
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
CONT="$RES/containerizacao"
mkdir -p "$CONT" "$RES/logs"
EXP=C; VER=shm; CAP=100; ATR=0

[ -f "$METRICAS" ] || { echo "Rode rodar_experimentos.sh antes (metricas.csv com cabecalho nao existe)."; exit 1; }
[ -f "$CONT/nanocpus.csv" ] || echo "cpus,repeticao,nanocpus" > "$CONT/nanocpus.csv"
[ -f "$CONT/tempos_container.csv" ] || echo "cpus,repeticao,started_at,finished_at,exit_code" > "$CONT/tempos_container.csv"
CAB=$(head -n1 "$METRICAS")
[ -f "$CONT/metricas_cont.csv" ] || echo "cpus,$CAB" > "$CONT/metricas_cont.csv"

rodar() { # cpus rep
  local c=$1 r=$2 tent=0
  while [ "$tent" -lt "$MAX_TENT" ]; do
    tent=$((tent+1))
    local nome="cont_c${c}_r${r}_$$_$tent"
    local stats="$CONT/docker_stats_cpus${c}_rep${r}.csv"
    local saida="$RES/logs/saida_cont_c${c}_r${r}.txt"
    local antes; antes=$(linhas "$METRICAS")
    docker create --name "$nome" --cpus="$c" \
      -v "$RAIZ/entradas:/app/entradas:ro" -v "$RES:/app/resultados" -w /app \
      "$IMAGEM" "$BIN" "$(nome_entrada "$EXP")" --versao "$VER" --capacidade "$CAP" --atraso-us "$ATR" \
      ${FLAG_EXP:+$FLAG_EXP "$EXP"} ${FLAG_REP:+$FLAG_REP "$r"} >/dev/null || return 1
    docker inspect "$nome" > "$CONT/inspect_cpus${c}_rep${r}.json"
    local nano; nano=$(docker inspect -f '{{.HostConfig.NanoCpus}}' "$nome")
    echo "timestamp_ms;cpu_perc;mem_usage;mem_perc" > "$stats"
    docker start "$nome" >/dev/null
    while [ "$(docker inspect -f '{{.State.Running}}' "$nome" 2>/dev/null)" = "true" ]; do
      local ts; ts=$(date +%s%3N)
      docker stats --no-stream --format '{{.CPUPerc}};{{.MemUsage}};{{.MemPerc}}' "$nome" 2>/dev/null \
        | sed "s/^/${ts};/" >> "$stats"
      sleep 1
    done
    local rc; rc=$(docker wait "$nome")
    local ini fim
    ini=$(docker inspect -f '{{.State.StartedAt}}' "$nome"); fim=$(docker inspect -f '{{.State.FinishedAt}}' "$nome")
    docker logs "$nome" > "$saida" 2>/dev/null
    docker rm "$nome" >/dev/null
    local depois motivo=""; depois=$(linhas "$METRICAS")
    if [ "$rc" -ne 0 ]; then motivo="codigo_saida_$rc"
    elif [ "$depois" -ne "$(esperado_depois "$antes")" ]; then motivo="metricas_nao_registradas"
    else motivo=$(verificar_saida "$EXP" "$saida"); fi
    if [ -z "$motivo" ]; then
      sed -n "${depois}p" "$METRICAS" | sed "s/^/${c},/" >> "$CONT/metricas_cont.csv"
      truncar_metricas "$antes"
      echo "$c,$r,$nano" >> "$CONT/nanocpus.csv"
      echo "$c,$r,$ini,$fim,$rc" >> "$CONT/tempos_container.csv"
      return 0
    fi
    echo "  FALHA ($motivo) cpus=$c rep=$r tentativa=$tent"
    registrar_falha "CONT_$EXP" "$VER" "$CAP" "$ATR" "$r" "$tent" "$motivo (cpus=$c)"
    [ "$depois" -gt "$antes" ] && truncar_metricas "$antes"
  done
  return 1
}

for c in 1 2; do
  for r in $(seq 1 "$REPS"); do
    echo "cpus=$c rep=$r"; rodar "$c" "$r" || echo "  ABANDONADA"
  done
done
echo "Pronto: $CONT"
