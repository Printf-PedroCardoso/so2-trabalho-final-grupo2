#!/bin/sh
# Autoria: Adriano Faleiro Gregório (Pessoa 4)
# Coleta as informacoes de ambiente pedidas na secao "Ambiente" do
# enunciado e grava em resultados/ambiente.txt.
#
# Rodar no HOST Linux (ou no WSL, se o Docker Desktop usar WSL 2), na
# mesma maquina onde os experimentos forem executados:
#   sh scripts/coletar_ambiente.sh
#
# Se o Docker estiver disponivel, tambem registra a versao do Docker e o
# que o container enxerga (kernel, CPUs, gcc) com --cpus=1 e --cpus=2.

SAIDA=resultados/ambiente.txt
IMAGEM=${IMAGEM:-so2-grupo2}
mkdir -p resultados

{
    echo "== Coletado em: $(date '+%Y-%m-%d %H:%M:%S %z')"
    echo
    echo "== Processador"
    if command -v lscpu >/dev/null 2>&1; then
        lscpu | grep -E '^(Model name|Nome do modelo|Socket|Core|Thread|CPU\(s\)|Núcleo|Thread\(s\))' || lscpu
    else
        grep -m1 'model name' /proc/cpuinfo
        echo "Processadores logicos: $(nproc)"
    fi
    echo
    echo "== Memoria RAM"
    free -h 2>/dev/null || grep MemTotal /proc/meminfo
    echo
    echo "== Sistema operacional e kernel"
    if [ -f /etc/os-release ]; then . /etc/os-release; echo "SO: $PRETTY_NAME"; fi
    echo "Kernel: $(uname -r) ($(uname -m))"
    echo
    echo "== Compilador (host)"
    gcc --version 2>/dev/null | head -1 || echo "gcc nao instalado no host"
    echo "Flags: $(grep -E '^CFLAGS|^LDFLAGS' Makefile | tr -s ' ' | tr '\n' ' ')"

    if command -v docker >/dev/null 2>&1; then
        echo
        echo "== Docker"
        docker version --format 'Cliente {{.Client.Version}}, servidor {{.Server.Version}}' 2>&1
        docker info --format 'CPUs do daemon: {{.NCPU}}, memoria: {{.MemTotal}} bytes, cgroup v{{.CgroupVersion}}' 2>&1
        for c in 1 2; do
            echo
            echo "== Dentro do container (--cpus=$c, imagem $IMAGEM)"
            docker run --rm --cpus="$c" "$IMAGEM" sh -c '
                . /etc/os-release; echo "SO da imagem: $PRETTY_NAME"
                echo "Kernel visto no container: $(uname -r)"
                echo "nproc no container: $(nproc)"
                echo "cpu.max (cgroup v2): $(cat /sys/fs/cgroup/cpu.max 2>/dev/null || echo n/d)"
                gcc --version | head -1' 2>&1
        done
    fi
} | tee "$SAIDA"

echo
echo "Gravado em $SAIDA"
