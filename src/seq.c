#include "common.h" /* Autoria: Pedro Cardoso da Mata (Pessoa 1) */

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CSV_LINHA_MAX 256
#define CSV_BUF_IO    65536

/* -------------------------------------------------------------------------
 * Etapa P1 - Leitor do arquivo CSV
 * ------------------------------------------------------------------------- */

int p1_abrir_csv(FILE **fp, const char *caminho) {
    if (!fp || !caminho) {
        return -1;
    }

    *fp = fopen(caminho, "r");
    if (!*fp) {
        fprintf(stderr, "Erro ao abrir arquivo '%s': %s\n", caminho, strerror(errno));
        return -1;
    }

    /* Aumenta o buffer de leitura para reduzir syscalls em arquivos grandes */
    setvbuf(*fp, NULL, _IOFBF, CSV_BUF_IO);

    /* Descarta a linha de cabecalho (id,servico,status,tempo_resposta_ms) */
    char cabecalho[CSV_LINHA_MAX];
    if (!fgets(cabecalho, sizeof(cabecalho), *fp)) {
        if (ferror(*fp)) {
            perror("fgets (cabecalho CSV)");
            fclose(*fp);
            *fp = NULL;
            return -1;
        }
    }

    return 0;
}

static int linha_vazia(const char *s) {
    while (*s != '\0') {
        if (!isspace((unsigned char)*s)) {
            return 0;
        }
        s++;
    }
    return 1;
}

int p1_ler_proximo_registro(FILE *fp, msg_t *msg) {
    char linha[CSV_LINHA_MAX];

    while (fgets(linha, sizeof(linha), fp) != NULL) {
        if (linha_vazia(linha)) {
            continue;
        }

        char *p = linha;
        char *fim = NULL;

        /* Campo 1: id */
        errno = 0;
        unsigned long id = strtoul(p, &fim, 10);
        if (errno != 0 || fim == p || *fim != ',') {
            fprintf(stderr, "Erro de formato no campo 'id': %s", linha);
            return -1;
        }
        p = fim + 1;

        /* Campo 2: servico */
        char *virgula = strchr(p, ',');
        if (!virgula) {
            fprintf(stderr, "Erro de formato no campo 'servico': %s", linha);
            return -1;
        }
        size_t serv_len = (size_t)(virgula - p);
        if (serv_len >= SERVICO_TAM) {
            serv_len = SERVICO_TAM - 1;
        }

        /* Campo 3: status */
        char *p_status = virgula + 1;
        errno = 0;
        unsigned long status = strtoul(p_status, &fim, 10);
        if (errno != 0 || fim == p_status || *fim != ',') {
            fprintf(stderr, "Erro de formato no campo 'status': %s", linha);
            return -1;
        }

        /* Campo 4: tempo_resposta_ms */
        char *p_tempo = fim + 1;
        errno = 0;
        unsigned long tempo_ms = strtoul(p_tempo, &fim, 10);
        if (errno != 0 || fim == p_tempo ||
            (*fim != '\0' && *fim != '\n' && *fim != '\r' && !isspace((unsigned char)*fim))) {
            fprintf(stderr, "Erro de formato no campo 'tempo_resposta_ms': %s", linha);
            return -1;
        }

        memset(msg, 0, sizeof(*msg));
        msg->tipo = MSG_TIPO_REGISTRO;
        msg->id = (uint32_t)id;
        memcpy(msg->servico, p, serv_len);
        msg->servico[serv_len] = '\0';
        msg->status = (uint16_t)status;
        msg->tempo_ms = (uint32_t)tempo_ms;
        return 1;
    }

    if (ferror(fp)) {
        perror("fgets (leitura CSV)");
        return -1;
    }

    return 0; /* EOF */
}

void p1_criar_msg_fim(msg_t *msg, uint64_t lidos) {
    memset(msg, 0, sizeof(*msg));
    msg->tipo = MSG_TIPO_FIM;
    msg->lidos = lidos;
    msg->sem_erro = 0;
}

/* -------------------------------------------------------------------------
 * Etapa P2 - Filtro de erros (status >= 400)
 * ------------------------------------------------------------------------- */

int p2_eh_erro(const msg_t *msg) {
    return msg->status >= STATUS_HTTP_MIN;
}

void p2_completar_msg_fim(msg_t *msg, uint64_t sem_erro) {
    msg->sem_erro = sem_erro;
}

/* -------------------------------------------------------------------------
 * Etapa P3 - Contador de erros e exibicao do resultado final
 * ------------------------------------------------------------------------- */

void p3_inicializar(p3_estado_t *estado) {
    memset(estado, 0, sizeof(*estado));
}

void p3_processar_registro(p3_estado_t *estado, const msg_t *msg, uint32_t atraso_us) {
    estado->total_com_erro++;
    estado->soma_tempo_erros_ms += msg->tempo_ms;

    if (msg->status < STATUS_HTTP_MAX) {
        estado->contagem_status[msg->status]++;
    }

    if (atraso_us > 0) {
        usleep(atraso_us);
    }
}

void p3_processar_fim(p3_estado_t *estado, const msg_t *msg) {
    estado->total_lidos = msg->lidos;
    estado->total_sem_erro = msg->sem_erro;
}

void p3_imprimir_resultado(const p3_estado_t *estado) {
    printf("Total de registros: %" PRIu64 "\n", estado->total_lidos);
    printf("Registros sem erro: %" PRIu64 "\n", estado->total_sem_erro);
    printf("Registros com erro: %" PRIu64 "\n", estado->total_com_erro);

    if (estado->total_com_erro > 0) {
        printf("\n");
        for (int status = STATUS_HTTP_MIN; status < STATUS_HTTP_MAX; status++) {
            if (estado->contagem_status[status] > 0) {
                printf("Status %d: %" PRIu64 "\n", status, estado->contagem_status[status]);
            }
        }

        double media = (double)estado->soma_tempo_erros_ms / (double)estado->total_com_erro;
        printf("\nTempo médio de resposta dos erros: %.2f ms\n", media);
    } else {
        printf("\nTempo médio de resposta dos erros: não aplicável\n");
    }

    fflush(stdout);
}

/* -------------------------------------------------------------------------
 * Versao Sequencial (--versao seq)
 * Executa P1, P2 e P3 em processo unico chamando as mesmas funcoes, sem IPC.
 * ------------------------------------------------------------------------- */

int executar_seq(const config_t *cfg) {
    struct timespec t_inicio, t_fim;
    tempo_agora(&t_inicio);

    FILE *fp = NULL;
    if (p1_abrir_csv(&fp, cfg->arquivo_entrada) != 0) {
        return 1;
    }

    p3_estado_t estado;
    p3_inicializar(&estado);

    msg_t msg;
    uint64_t lidos = 0;
    uint64_t sem_erro = 0;
    int r;

    while ((r = p1_ler_proximo_registro(fp, &msg)) == 1) {
        lidos++;
        if (p2_eh_erro(&msg)) {
            p3_processar_registro(&estado, &msg, cfg->atraso_us);
        } else {
            sem_erro++;
        }
    }

    fclose(fp);

    if (r < 0) {
        return 1;
    }

    /* Propaga a mensagem de fim seguindo exatamente o mesmo fluxo P1 -> P2 -> P3 */
    p1_criar_msg_fim(&msg, lidos);
    p2_completar_msg_fim(&msg, sem_erro);
    p3_processar_fim(&estado, &msg);
    p3_imprimir_resultado(&estado);

    tempo_agora(&t_fim);

    metricas_execucao_t met;
    memset(&met, 0, sizeof(met));
    met.tempo_total_s = tempo_decorrido_s(&t_inicio, &t_fim);
    met.total_registros = lidos;
    met.vazao_reg_s = (met.tempo_total_s > 0.0) ? ((double)lidos / met.tempo_total_s) : 0.0;
    met.tem_ipc = 0;

    if (metricas_registrar_csv(cfg, &met) != 0) {
        return 1;
    }

    return 0;
}
