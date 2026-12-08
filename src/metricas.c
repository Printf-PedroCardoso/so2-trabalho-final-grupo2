#include "common.h" /* Autoria: Pedro Cardoso da Mata (Pessoa 1) */

#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *CABECALHO_METRICAS =
    "experimento,versao,capacidade,atraso_us,repeticao,"
    "tempo_total_s,vazao_reg_s,"
    "escrita_p1_s,escrita_p2_s,leitura_p2_s,leitura_p3_s,"
    "msgs_p1,msgs_p2,msgs_p3\n";

void tempo_agora(struct timespec *ts) {
    if (clock_gettime(CLOCK_MONOTONIC, ts) != 0) {
        perror("clock_gettime(CLOCK_MONOTONIC)");
        ts->tv_sec = 0;
        ts->tv_nsec = 0;
    }
}

double tempo_decorrido_s(const struct timespec *inicio, const struct timespec *fim) {
    double seg = (double)(fim->tv_sec - inicio->tv_sec);
    double nseg = (double)(fim->tv_nsec - inicio->tv_nsec) * 1e-9;
    return seg + nseg;
}

const char *versao_para_str(versao_t v) {
    switch (v) {
        case VERSAO_SEQ:  return "seq";
        case VERSAO_PIPE: return "pipe";
        case VERSAO_SHM:  return "shm";
        default:          return "invalida";
    }
}

int metricas_caminho_temp(char *buf, size_t tam, pid_t pai_pid, int etapa) {
    int escrito = snprintf(buf, tam, "/tmp/pipeline_metricas_%ld_p%d.tmp",
                           (long)pai_pid, etapa);
    if (escrito < 0 || (size_t)escrito >= tam) {
        return -1;
    }
    return 0;
}

int metricas_salvar_filho(const char *caminho, const metricas_filho_t *m) {
    FILE *fp = fopen(caminho, "w");
    if (!fp) {
        perror("fopen (metricas_salvar_filho)");
        return -1;
    }

    int ret = fprintf(fp, "%.9f %.9f %" PRIu64 " %" PRIu64 "\n",
                      m->tempo_escrita_s,
                      m->tempo_leitura_s,
                      m->msgs,
                      m->total_registros);
    if (ret < 0) {
        perror("fprintf (metricas_salvar_filho)");
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        perror("fclose (metricas_salvar_filho)");
        return -1;
    }

    return 0;
}

int metricas_carregar_filho(const char *caminho, metricas_filho_t *m, int remover_apos_ler) {
    FILE *fp = fopen(caminho, "r");
    if (!fp) {
        perror("fopen (metricas_carregar_filho)");
        return -1;
    }

    memset(m, 0, sizeof(*m));
    int lidos = fscanf(fp, "%lf %lf %" SCNu64 " %" SCNu64,
                       &m->tempo_escrita_s,
                       &m->tempo_leitura_s,
                       &m->msgs,
                       &m->total_registros);
    fclose(fp);

    if (remover_apos_ler) {
        unlink(caminho);
    }

    if (lidos != 4) {
        fprintf(stderr, "Erro: formato invalido no arquivo temporario '%s'\n", caminho);
        return -1;
    }

    return 0;
}

static int garantir_diretorio_pai(const char *caminho) {
    size_t len = strlen(caminho);
    char *copia = malloc(len + 1);
    if (!copia) {
        perror("malloc");
        return -1;
    }
    memcpy(copia, caminho, len + 1);

    for (char *p = copia + 1; *p != '\0'; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(copia, 0755) != 0 && errno != EEXIST) {
                perror("mkdir");
                free(copia);
                return -1;
            }
            *p = '/';
        }
    }

    free(copia);
    return 0;
}

int metricas_registrar_csv(const config_t *cfg, const metricas_execucao_t *m) {
    if (!cfg || !m) {
        return -1;
    }
    if (!cfg->gravar_metricas) {
        return 0;
    }

    const char *caminho = cfg->arquivo_metricas ? cfg->arquivo_metricas : METRICAS_CAMINHO_PADRAO;
    if (garantir_diretorio_pai(caminho) != 0) {
        return -1;
    }

    FILE *fp = fopen(caminho, "a+");
    if (!fp) {
        perror("fopen (resultados/metricas.csv)");
        return -1;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        perror("fseek");
        fclose(fp);
        return -1;
    }

    long tamanho = ftell(fp);
    if (tamanho == 0) {
        if (fputs(CABECALHO_METRICAS, fp) == EOF) {
            perror("fputs (cabecalho metricas)");
            fclose(fp);
            return -1;
        }
    }

    double vazao = m->vazao_reg_s;
    if (vazao <= 0.0 && m->tempo_total_s > 0.0) {
        vazao = (double)m->total_registros / m->tempo_total_s;
    }

    char cap_str[32] = "";
    if (cfg->capacidade_informada || cfg->versao == VERSAO_SHM) {
        snprintf(cap_str, sizeof(cap_str), "%zu", cfg->capacidade);
    }

    const char *exp_str = cfg->experimento ? cfg->experimento : "";

    int ret;
    if (!m->tem_ipc) {
        /* Versao sequencial: campos referentes a comunicacao permanecem vazios */
        ret = fprintf(fp, "%s,%s,%s,%" PRIu32 ",%d,%.6f,%.2f,,,,,,,\n",
                      exp_str,
                      versao_para_str(cfg->versao),
                      cap_str,
                      cfg->atraso_us,
                      cfg->repeticao,
                      m->tempo_total_s,
                      vazao);
    } else {
        ret = fprintf(fp,
                      "%s,%s,%s,%" PRIu32 ",%d,%.6f,%.2f,"
                      "%.6f,%.6f,%.6f,%.6f,"
                      "%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\n",
                      exp_str,
                      versao_para_str(cfg->versao),
                      cap_str,
                      cfg->atraso_us,
                      cfg->repeticao,
                      m->tempo_total_s,
                      vazao,
                      m->escrita_p1_s,
                      m->escrita_p2_s,
                      m->leitura_p2_s,
                      m->leitura_p3_s,
                      m->msgs_p1,
                      m->msgs_p2,
                      m->msgs_p3);
    }

    if (ret < 0) {
        perror("fprintf (metricas.csv)");
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        perror("fclose (metricas.csv)");
        return -1;
    }

    return 0;
}
