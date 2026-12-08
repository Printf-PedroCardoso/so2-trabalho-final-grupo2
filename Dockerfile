# Autoria: Adriano Faleiro Gregório (Pessoa 4)
# Imagem usada em todos os testes e experimentos do Grupo 2.
#
# Construir:  docker build -t so2-grupo2 .
# Exportar:   docker save -o so2-grupo2.tar so2-grupo2
# Carregar:   docker load -i so2-grupo2.tar
#
# entradas/ e resultados/ nao entram na imagem: sao montados como volume
# na hora de rodar (veja README.md), para que os CSVs gerados fiquem no
# host e as entradas sejam sempre os mesmos arquivos.
FROM debian:bookworm-slim

# gcc/make/libc6-dev: compilar com gcc -O2 -Wall -Wextra
# python3: geradores de entrada e saida esperada dos testes
RUN apt-get update \
 && apt-get install -y --no-install-recommends gcc make libc6-dev python3 \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY Makefile ./
COPY src/ src/
COPY geradores/ geradores/
COPY scripts/ scripts/
COPY tests/ tests/

# Remove CR caso o repositorio tenha sido clonado no Windows com CRLF,
# e compila o binario ./pipeline dentro da imagem.
RUN find geradores scripts tests -type f \( -name '*.sh' -o -name '*.py' \) \
        -exec sed -i 's/\r$//' {} + \
 && make clean && make

CMD ["bash"]
