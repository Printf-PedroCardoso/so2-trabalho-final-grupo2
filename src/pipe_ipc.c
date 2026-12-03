#include "common.h"

#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

static int enviar_msg(int fd, const msg_t *msg, double *tempo_acum) {
    const char *buf = (const char *)msg;
    size_t enviado = 0;
    struct timespec ini, fim;

    tempo_agora(&ini);
    while (enviado < sizeof(*msg)) {
        ssize_t n = write(fd, buf + enviado, sizeof(*msg) - enviado);
        if (n <= 0) {
            perror("write");
            return -1;
        }
        enviado += (size_t)n;
    }
    tempo_agora(&fim);

    *tempo_acum += tempo_decorrido_s(&ini, &fim);
    return 0;
}

// trata leituras parciais ate montar struct msg_t 
static int receber_msg(int fd, msg_t *msg, double *tempo_acum) {
    char *buf = (char *)msg;
    size_t lido = 0;
    struct timespec ini, fim;

    tempo_agora(&ini);
    while (lido < sizeof(*msg)) {
        ssize_t n = read(fd, buf + lido, sizeof(*msg) - lido);
        if (n <= 0) {
            if (n < 0) perror("read");
            return -1;
        }
        lido += (size_t)n;
    }
    tempo_agora(&fim);

    *tempo_acum += tempo_decorrido_s(&ini, &fim);
    return 0;
}

static void processo_p1(const config_t *cfg, int fd_out, const char *arq_met) {
    FILE *fp = NULL;
    if (p1_abrir_csv(&fp, cfg->arquivo_entrada) != 0) {
        _exit(1);
    }

    msg_t msg;
    uint64_t lidos = 0;
    double tempo_escrita = 0.0;
    int r;

    while ((r = p1_ler_proximo_registro(fp, &msg)) == 1) {
        lidos++;
        if (enviar_msg(fd_out, &msg, &tempo_escrita) != 0) {
            fclose(fp);
            _exit(1);
        }
    }
    fclose(fp);

    if (r < 0) {
        _exit(1);
    }

    p1_criar_msg_fim(&msg, lidos);
    if (enviar_msg(fd_out, &msg, &tempo_escrita) != 0) {
        _exit(1);
    }
    close(fd_out);

    metricas_filho_t m = {0};
    m.tempo_escrita_s = tempo_escrita;
    m.msgs = lidos;
    m.total_registros = lidos;

    if (metricas_salvar_filho(arq_met, &m) != 0) {
        _exit(1);
    }
    _exit(0);
}

static void processo_p2(int fd_in, int fd_out, const char *arq_met) {
    msg_t msg;
    uint64_t sem_erro = 0;
    uint64_t enviados = 0;
    double tempo_leitura = 0.0;
    double tempo_escrita = 0.0;

    while (1) {
        if (receber_msg(fd_in, &msg, &tempo_leitura) != 0) {
            _exit(1);
        }

        if (msg.tipo == MSG_TIPO_FIM) {
            p2_completar_msg_fim(&msg, sem_erro);
            if (enviar_msg(fd_out, &msg, &tempo_escrita) != 0) {
                _exit(1);
            }
            break;
        }

        if (p2_eh_erro(&msg)) {
            if (enviar_msg(fd_out, &msg, &tempo_escrita) != 0) {
                _exit(1);
            }
            enviados++;
        } else {
            sem_erro++;
        }
    }

    close(fd_in);
    close(fd_out);

    metricas_filho_t m = {0};
    m.tempo_leitura_s = tempo_leitura;
    m.tempo_escrita_s = tempo_escrita;
    m.msgs = enviados;

    if (metricas_salvar_filho(arq_met, &m) != 0) {
        _exit(1);
    }
    _exit(0);
}

static void processo_p3(const config_t *cfg, int fd_in, const char *arq_met) {
    p3_estado_t estado;
    p3_inicializar(&estado);

    msg_t msg;
    uint64_t recebidos = 0;
    double tempo_leitura = 0.0;

    while (1) {
        if (receber_msg(fd_in, &msg, &tempo_leitura) != 0) {
            _exit(1);
        }

        if (msg.tipo == MSG_TIPO_FIM) {
            p3_processar_fim(&estado, &msg);
            break;
        }

        p3_processar_registro(&estado, &msg, cfg->atraso_us);
        recebidos++;
    }

    close(fd_in);
    p3_imprimir_resultado(&estado);

    metricas_filho_t m = {0};
    m.tempo_leitura_s = tempo_leitura;
    m.msgs = recebidos;

    if (metricas_salvar_filho(arq_met, &m) != 0) {
        _exit(1);
    }
    _exit(0);
}

int executar_pipe(const config_t *cfg) {
    pid_t pai = getpid();
    char arq_p1[128], arq_p2[128], arq_p3[128];

    if (metricas_caminho_temp(arq_p1, sizeof(arq_p1), pai, 1) != 0 ||
        metricas_caminho_temp(arq_p2, sizeof(arq_p2), pai, 2) != 0 ||
        metricas_caminho_temp(arq_p3, sizeof(arq_p3), pai, 3) != 0) {
        fprintf(stderr, "Erro ao gerar nomes dos arquivos temporarios.\n");
        return 1;
    }

    int p12[2], p23[2];
    if (pipe(p12) == -1) {
        perror("pipe p12");
        return 1;
    }
    if (pipe(p23) == -1) {
        perror("pipe p23");
        close(p12[0]);
        close(p12[1]);
        return 1;
    }

    struct timespec t_inicio, t_fim;
    tempo_agora(&t_inicio);

    pid_t pid1 = fork();
    if (pid1 < 0) {
        perror("fork P1");
        return 1;
    }
    if (pid1 == 0) {
        close(p12[0]);
        close(p23[0]);
        close(p23[1]);
        processo_p1(cfg, p12[1], arq_p1);
    }

    pid_t pid2 = fork();
    if (pid2 < 0) {
        perror("fork P2");
        return 1;
    }
    if (pid2 == 0) {
        close(p12[1]);
        close(p23[0]);
        processo_p2(p12[0], p23[1], arq_p2);
    }

    pid_t pid3 = fork();
    if (pid3 < 0) {
        perror("fork P3");
        return 1;
    }
    if (pid3 == 0) {
        close(p12[0]);
        close(p12[1]);
        close(p23[1]);
        processo_p3(cfg, p23[0], arq_p3);
    }

    // fecha td no pai pra nao segurar os pipes abertos 
    close(p12[0]);
    close(p12[1]);
    close(p23[0]);
    close(p23[1]);

    int st1 = 0, st2 = 0, st3 = 0;
    if (waitpid(pid1, &st1, 0) == -1 ||
        waitpid(pid2, &st2, 0) == -1 ||
        waitpid(pid3, &st3, 0) == -1) {
        perror("waitpid");
        return 1;
    }

    tempo_agora(&t_fim);

    if (!WIFEXITED(st1) || WEXITSTATUS(st1) != 0 ||
        !WIFEXITED(st2) || WEXITSTATUS(st2) != 0 ||
        !WIFEXITED(st3) || WEXITSTATUS(st3) != 0) {
        unlink(arq_p1);
        unlink(arq_p2);
        unlink(arq_p3);
        fprintf(stderr, "Falha em um dos processos do pipe.\n");
        return 1;
    }

    metricas_filho_t mp1, mp2, mp3;
    if (metricas_carregar_filho(arq_p1, &mp1, 1) != 0 ||
        metricas_carregar_filho(arq_p2, &mp2, 1) != 0 ||
        metricas_carregar_filho(arq_p3, &mp3, 1) != 0) {
        return 1;
    }

    metricas_execucao_t met = {0};
    met.tempo_total_s = tempo_decorrido_s(&t_inicio, &t_fim);
    met.total_registros = mp1.total_registros;
    if (met.tempo_total_s > 0.0) {
        met.vazao_reg_s = (double)met.total_registros / met.tempo_total_s;
    }
    met.tem_ipc = 1;
    met.escrita_p1_s = mp1.tempo_escrita_s;
    met.escrita_p2_s = mp2.tempo_escrita_s;
    met.leitura_p2_s = mp2.tempo_leitura_s;
    met.leitura_p3_s = mp3.tempo_leitura_s;
    met.msgs_p1 = mp1.msgs;
    met.msgs_p2 = mp2.msgs;
    met.msgs_p3 = mp3.msgs;

    if (metricas_registrar_csv(cfg, &met) != 0) {
        return 1;
    }

    return 0;
}