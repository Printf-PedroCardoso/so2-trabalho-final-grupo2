#!/bin/sh
# Roda dentro de Linux, na raiz do projeto (apos make). Compara seq/pipe/shm.
set -e
D=$(mktemp -d)
sh tests/gerar_csv.sh 6 50 > $D/seis.csv
sh tests/gerar_csv.sh 1000 0 > $D/zero.csv
sh tests/gerar_csv.sh 1000 100 > $D/cem.csv
sh tests/gerar_csv.sh 1 100 > $D/um.csv
sh tests/gerar_csv.sh 10000 100 > $D/grande.csv
for f in seis zero cem um; do
  ./pipeline --versao seq --sem-metricas $D/$f.csv > $D/$f.seq 2>&1 || ./pipeline $D/$f.csv --versao seq --sem-metricas > $D/$f.seq 2>&1
  ./pipeline $D/$f.csv --versao pipe --sem-metricas > $D/$f.pipe 2>&1
  ./pipeline $D/$f.csv --versao shm --sem-metricas > $D/$f.shm 2>&1
  diff $D/$f.seq $D/$f.shm && diff $D/$f.pipe $D/$f.shm && echo "OK $f"
done
for c in 1 10 100 1000; do
  timeout 120 ./pipeline $D/grande.csv --versao shm --capacidade $c --atraso-us 1000 --metricas $D/m.csv > /dev/null && echo "OK cap=$c"
done
cat $D/m.csv
