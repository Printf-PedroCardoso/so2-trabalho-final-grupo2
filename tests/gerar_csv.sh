#!/bin/sh
# Autoria: Matheus Alves da Costa (Pessoa 3)
# uso: gerar_csv.sh N PERCENT_ERRO > arquivo.csv
echo "id,servico,status,tempo_resposta_ms"
awk -v n="$1" -v p="$2" 'BEGIN{for(i=1;i<=n;i++){e=((i*37)%100)<p; s=e?(i%2?500:404):200; printf "%d,svc%d,%d,%d\n",i,i%5,s,10+i%90}}'
