#!/bin/sh
# Autoria: Matheus Alves da Costa (Pessoa 3)
# Compara (diff) a saida de seq, pipe e shm com a saida esperada do enunciado
# (exemplo de 6 registros). Rodar em Linux, na raiz do projeto, apos `make`.
D=$(mktemp -d)
falhas=0
for v in seq pipe shm; do
  ./pipeline tests/exemplo_enunciado.csv --versao $v --sem-metricas > $D/$v.out 2>$D/$v.err
  rc=$?
  if [ $rc -ne 0 ]; then echo "FALHA $v: codigo de saida $rc"; falhas=1; continue; fi
  if diff tests/exemplo_enunciado.esperado.txt $D/$v.out; then
    echo "OK $v"
  else
    echo "FALHA $v: saida difere do enunciado"; falhas=1
  fi
done
rm -rf "$D"
exit $falhas
