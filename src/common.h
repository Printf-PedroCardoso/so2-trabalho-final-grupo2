#ifndef COMMON_H /* Autoria: Pedro Cardoso da Mata (Pessoa 1) */
#define COMMON_H

#define _GNU_SOURCE

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>
#include <time.h>

/* -------------------------------------------------------------------------
 * Constantes gerais do pipeline (Grupo 2 - Comunicação Entre Processos)
 * ------------------------------------------------------------------------- */

#define MSG_TIPO_REGISTRO 0
#define MSG_TIPO_FIM      1

#define SERVICO_TAM       16
#define STATUS_HTTP_MIN   400
#define STATUS_HTTP_MAX   1000 /* códigos HTTP válidos vão até 599; margem segura até 999 */

#define CAPACIDADE_PADRAO 100
#define METRICAS_CAMINHO_PADRAO "resultados/metricas.csv"

/* -------------------------------------------------------------------------
 * Estrutura de mensagem trafegada em todos os canais (P1 -> P2 -> P3)
 * Definida exatamente conforme especificação do enunciado.
 * ------------------------------------------------------------------------- */
typedef struct {
    uint8_t  tipo;               /* 0 = registro, 1 = fim */
    uint32_t id;
    char     servico[SERVICO_TAM];
    uint16_t status;
    uint32_t tempo_ms;
    uint64_t lidos;              /* preenchido pelo P1 na mensagem de fim */
    uint64_t sem_erro;           /* preenchido pelo P2 na mensagem de fim */
} msg_t;

/* -------------------------------------------------------------------------
 * Configuração obtida via linha de comando (CLI)
 * ------------------------------------------------------------------------- */
typedef enum {
    VERSAO_INVALIDA = 0,
    VERSAO_SEQ,
    VERSAO_PIPE,
    VERSAO_SHM
} versao_t;

typedef struct {
    const char *arquivo_entrada;
    versao_t    versao;
    size_t      capacidade;
    int         capacidade_informada;
    uint32_t    atraso_us;
    const char *experimento;     /* opcional (--experimento), padrão "" */
    int         repeticao;       /* opcional (--repeticao), padrão 1 */
    const char *arquivo_metricas;/* opcional (--metricas), padrão resultados/metricas.csv */
    int         gravar_metricas; /* 1 por padrão; 0 se --sem-metricas */
} config_t;

/* -------------------------------------------------------------------------
 * Estado da etapa P3 (contabilização de erros e tempos de resposta)
 * ------------------------------------------------------------------------- */
typedef struct {
    uint64_t total_lidos;
    uint64_t total_sem_erro;
    uint64_t total_com_erro;
    uint64_t soma_tempo_erros_ms;
    uint64_t contagem_status[STATUS_HTTP_MAX];
} p3_estado_t;

/* -------------------------------------------------------------------------
 * Estruturas de métricas de desempenho (CLOCK_MONOTONIC)
 * ------------------------------------------------------------------------- */
typedef struct {
    double   tempo_escrita_s;
    double   tempo_leitura_s;
    uint64_t msgs;
    uint64_t total_registros;    /* preenchido por P1 (ou P3) para o pai calcular vazão */
} metricas_filho_t;

typedef struct {
    double   tempo_total_s;
    double   vazao_reg_s;
    uint64_t total_registros;
    int      tem_ipc;            /* 0 = seq (campos IPC vazios), 1 = pipe/shm */
    double   escrita_p1_s;
    double   escrita_p2_s;
    double   leitura_p2_s;
    double   leitura_p3_s;
    uint64_t msgs_p1;
    uint64_t msgs_p2;
    uint64_t msgs_p3;
} metricas_execucao_t;

/* -------------------------------------------------------------------------
 * Lógica compartilhada das etapas P1, P2 e P3 (implementadas em src/seq.c)
 * Todas as versões (seq, pipe, shm) devem chamar exatamente estas funções.
 * ------------------------------------------------------------------------- */

/* P1 - Leitor */
int  p1_abrir_csv(FILE **fp, const char *caminho);
int  p1_ler_proximo_registro(FILE *fp, msg_t *msg);
void p1_criar_msg_fim(msg_t *msg, uint64_t lidos);

/* P2 - Filtro */
int  p2_eh_erro(const msg_t *msg);
void p2_completar_msg_fim(msg_t *msg, uint64_t sem_erro);

/* P3 - Contador */
void p3_inicializar(p3_estado_t *estado);
void p3_processar_registro(p3_estado_t *estado, const msg_t *msg, uint32_t atraso_us);
void p3_processar_fim(p3_estado_t *estado, const msg_t *msg);
void p3_imprimir_resultado(const p3_estado_t *estado);

/* -------------------------------------------------------------------------
 * Módulo de métricas e medição com CLOCK_MONOTONIC (src/metricas.c)
 * ------------------------------------------------------------------------- */
void   tempo_agora(struct timespec *ts);
double tempo_decorrido_s(const struct timespec *inicio, const struct timespec *fim);

const char *versao_para_str(versao_t v);

int metricas_caminho_temp(char *buf, size_t tam, pid_t pai_pid, int etapa);
int metricas_salvar_filho(const char *caminho, const metricas_filho_t *m);
int metricas_carregar_filho(const char *caminho, metricas_filho_t *m, int remover_apos_ler);
int metricas_registrar_csv(const config_t *cfg, const metricas_execucao_t *m);

/* -------------------------------------------------------------------------
 * Pontos de entrada das 3 versões do pipeline
 *   - executar_seq  : src/seq.c      (Pessoa 1)
 *   - executar_pipe : src/pipe_ipc.c (Pessoa 2)
 *   - executar_shm  : src/shm_ipc.c  (Pessoa 3)
 * Retornam 0 em sucesso e valor diferente de 0 em erro.
 * ------------------------------------------------------------------------- */
int executar_seq(const config_t *cfg);
int executar_pipe(const config_t *cfg);
int executar_shm(const config_t *cfg);

#endif /* COMMON_H */
