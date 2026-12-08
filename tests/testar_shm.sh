#!/bin/sh
# Autoria: Matheus Alves da Costa (Pessoa 3)
# Roda dentro de Linux, na raiz do projeto (apos make). Compara seq/pipe/shm.
set -e
D=$(mktemp -d)
sh tests/gerar_csv.sh 6 50 > $D/seis.csv
sh tests/gerar_csv.sh 1000 0 > $D/zero.csv
sh tests/gerar_csv.sh 1000 100 > $D/cem.csv
sh tests/gerar_csv.sh 1 100 > $D/um.csv
sh tests/gerar_csv.sh 10000 100 > $D/grande.csv
for f in seis zero cem um; do
  for v in seq pipe shm; do
    ./pipeline $D/$f.csv --versao $v --sem-metricas > $D/$f.$v 2>&1
  done
  if ! diff $D/$f.seq $D/$f.shm || ! diff $D/$f.pipe $D/$f.shm; then
    echo "FALHA diff $f"; exit 1
  fi
  echo "OK $f"
done
for c in 1 10 100 1000; do
  timeout 120 ./pipeline $D/grande.csv --versao shm --capacidade $c --atraso-us 1000 --metricas $D/m.csv > /dev/null
  echo "OK cap=$c"
done
cat $D/m.csv
# falha: arquivo inexistente nao pode travar (timeout daria 124)
rc=0
timeout 20 ./pipeline $D/nao_existe.csv --versao shm --sem-metricas >/dev/null 2>&1 || rc=$?
if [ $rc -eq 0 ] || [ $rc -eq 124 ]; then
  echo "FALHA: rc=$rc"; exit 1
fi
echo "OK falha sem travar (rc=$rc)"
