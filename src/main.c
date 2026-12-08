#include "common.h" /* Autoria: Pedro Cardoso da Mata (Pessoa 1) */

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* -------------------------------------------------------------------------
 * Implementacoes fracas (fallback) para pipe e shm:
 * Permitem compilar e testar a base da Pessoa 1 antes da integracao de
 * src/pipe_ipc.c (Pessoa 2) e src/shm_ipc.c (Pessoa 3). Quando esses
 * arquivos estiverem presentes em src/, o linker usa automaticamente as
 * definicoes fortes deles.
 * ------------------------------------------------------------------------- */
#if defined(__GNUC__)
__attribute__((weak))
int executar_pipe(const config_t *cfg) {
    (void)cfg;
    fprintf(stderr, "Erro: versao 'pipe' ainda nao integrada (adicione src/pipe_ipc.c).\n");
    return 1;
}

__attribute__((weak))
int executar_shm(const config_t *cfg) {
    (void)cfg;
    fprintf(stderr, "Erro: versao 'shm' ainda nao integrada (adicione src/shm_ipc.c).\n");
    return 1;
}
#endif

static void imprimir_uso(const char *prog) {
    fprintf(stderr,
            "Uso:\n"
            "  %s <entrada.csv> --versao seq|pipe|shm [opcoes]\n\n"
            "Opcoes:\n"
            "  --versao seq|pipe|shm   Versao do pipeline (obrigatorio)\n"
            "  --capacidade C          Capacidade dos buffers na versao shm (padrao: %d)\n"
            "  --atraso-us U           Atraso em microssegundos por registro no P3 (padrao: 0)\n"
            "  --experimento NOME      Identificador do experimento para metricas.csv (opcional)\n"
            "  --repeticao N           Numero da repeticao para metricas.csv (padrao: 1)\n"
            "  --metricas CAMINHO      Caminho do CSV de metricas (padrao: %s)\n"
            "  --sem-metricas          Nao grava linha no CSV de metricas\n"
            "  -h, --help              Exibe esta mensagem de ajuda\n",
            prog, CAPACIDADE_PADRAO, METRICAS_CAMINHO_PADRAO);
}

static int parse_u64(const char *s, uint64_t *out) {
    if (!s || *s == '\0' || *s == '-') {
        return -1;
    }
    errno = 0;
    char *fim = NULL;
    unsigned long long val = strtoull(s, &fim, 10);
    if (errno != 0 || fim == s || *fim != '\0') {
        return -1;
    }
    *out = (uint64_t)val;
    return 0;
}

static int parse_args(int argc, char **argv, config_t *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->versao = VERSAO_INVALIDA;
    cfg->capacidade = CAPACIDADE_PADRAO;
    cfg->capacidade_informada = 0;
    cfg->atraso_us = 0;
    cfg->experimento = "";
    cfg->repeticao = 1;
    cfg->arquivo_metricas = METRICAS_CAMINHO_PADRAO;
    cfg->gravar_metricas = 1;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];

        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            imprimir_uso(argv[0]);
            return 2; /* sinaliza saida limpa apos ajuda */
        } else if (strcmp(arg, "--versao") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Erro: --versao exige um valor (seq|pipe|shm).\n");
                return -1;
            }
            const char *v = argv[++i];
            if (strcmp(v, "seq") == 0) {
                cfg->versao = VERSAO_SEQ;
            } else if (strcmp(v, "pipe") == 0) {
                cfg->versao = VERSAO_PIPE;
            } else if (strcmp(v, "shm") == 0) {
                cfg->versao = VERSAO_SHM;
            } else {
                fprintf(stderr, "Erro: versao invalida '%s'. Use seq, pipe ou shm.\n", v);
                return -1;
            }
        } else if (strcmp(arg, "--capacidade") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Erro: --capacidade exige um inteiro positivo.\n");
                return -1;
            }
            uint64_t val = 0;
            if (parse_u64(argv[++i], &val) != 0 || val == 0 || val > (uint64_t)SIZE_MAX) {
                fprintf(stderr, "Erro: --capacidade invalida '%s'.\n", argv[i]);
                return -1;
            }
            cfg->capacidade = (size_t)val;
            cfg->capacidade_informada = 1;
        } else if (strcmp(arg, "--atraso-us") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Erro: --atraso-us exige um inteiro >= 0.\n");
                return -1;
            }
            uint64_t val = 0;
            if (parse_u64(argv[++i], &val) != 0 || val > UINT32_MAX) {
                fprintf(stderr, "Erro: --atraso-us invalido '%s'.\n", argv[i]);
                return -1;
            }
            cfg->atraso_us = (uint32_t)val;
        } else if (strcmp(arg, "--experimento") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Erro: --experimento exige um nome.\n");
                return -1;
            }
            cfg->experimento = argv[++i];
        } else if (strcmp(arg, "--repeticao") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Erro: --repeticao exige um inteiro >= 1.\n");
                return -1;
            }
            uint64_t val = 0;
            if (parse_u64(argv[++i], &val) != 0 || val == 0 || val > INT_MAX) {
                fprintf(stderr, "Erro: --repeticao invalida '%s'.\n", argv[i]);
                return -1;
            }
            cfg->repeticao = (int)val;
        } else if (strcmp(arg, "--metricas") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Erro: --metricas exige um caminho de arquivo.\n");
                return -1;
            }
            cfg->arquivo_metricas = argv[++i];
        } else if (strcmp(arg, "--sem-metricas") == 0) {
            cfg->gravar_metricas = 0;
        } else if (arg[0] == '-') {
            fprintf(stderr, "Erro: opcao desconhecida '%s'.\n", arg);
            return -1;
        } else {
            if (cfg->arquivo_entrada != NULL) {
                fprintf(stderr, "Erro: mais de um arquivo de entrada informado ('%s').\n", arg);
                return -1;
            }
            cfg->arquivo_entrada = arg;
        }
    }

    if (!cfg->arquivo_entrada) {
        fprintf(stderr, "Erro: arquivo de entrada CSV nao informado.\n");
        return -1;
    }

    if (cfg->versao == VERSAO_INVALIDA) {
        fprintf(stderr, "Erro: parametro obrigatorio --versao seq|pipe|shm ausente.\n");
        return -1;
    }

    return 0;
}

int main(int argc, char **argv) {
    config_t cfg;
    int status_parse = parse_args(argc, argv, &cfg);
    if (status_parse == 2) {
        return 0;
    }
    if (status_parse != 0) {
        imprimir_uso(argv[0]);
        return 1;
    }

    switch (cfg.versao) {
        case VERSAO_SEQ:
            return executar_seq(&cfg);
        case VERSAO_PIPE:
            return executar_pipe(&cfg);
        case VERSAO_SHM:
            return executar_shm(&cfg);
        default:
            fprintf(stderr, "Erro interno: versao desconhecida.\n");
            return 1;
    }
}
