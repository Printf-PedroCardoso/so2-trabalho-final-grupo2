#include "common.h" /* Autoria: Matheus Alves da Costa (Pessoa 3) */

#include <errno.h>
#include <limits.h>
#include <semaphore.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

/*
 * Buffer circular em memoria compartilhada (1 produtor, 1 consumidor).
 *
 * Nao ha mutex: cada buffer tem exatamente um produtor (que so mexe em
 * "cauda") e um consumidor (que so mexe em "cabeca"). Os semaforos garantem
 * que o produtor so escreve em slot livre (vagas) e o consumidor so le slot
 * ocupado (itens); como os indices nunca sao compartilhados entre escritores,
 * nao ha condicao de corrida. O post/wait tambem serve de barreira de memoria.
 */
typedef struct {
    sem_t  vagas;   /* comeca em C */
    sem_t  itens;   /* comeca em 0 */
    size_t cabeca;  /* proximo slot a remover (so o consumidor altera) */
    size_t cauda;   /* proximo slot a inserir (so o produtor altera) */
    msg_t  slots[]; /* C mensagens */
} buffer_t;

static int sem_wait_eintr(sem_t *s) {
    while (sem_wait(s) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            return -1;
        }
    }
    return 0;
}

static int buffer_inserir(buffer_t *b, size_t cap, const msg_t *msg, double *tempo_acum) {
    struct timespec ini, fim;
    tempo_agora(&ini);

    if (sem_wait_eintr(&b->vagas) != 0) return -1;
    b->slots[b->cauda] = *msg;
    b->cauda = (b->cauda + 1) % cap;
    if (sem_post(&b->itens) != 0) {
        perror("sem_post");
        return -1;
    }

    tempo_agora(&fim);
    *tempo_acum += tempo_decorrido_s(&ini, &fim);
    return 0;
}

static int buffer_remover(buffer_t *b, size_t cap, msg_t *msg, double *tempo_acum) {
    struct timespec ini, fim;
    tempo_agora(&ini);

    if (sem_wait_eintr(&b->itens) != 0) return -1;
    *msg = b->slots[b->cabeca];
    b->cabeca = (b->cabeca + 1) % cap;
    if (sem_post(&b->vagas) != 0) {
        perror("sem_post");
        return -1;
    }

    tempo_agora(&fim);
    *tempo_acum += tempo_decorrido_s(&ini, &fim);
    return 0;
}

static int buffer_iniciar(buffer_t *b, size_t cap) {
    b->cabeca = 0;
    b->cauda = 0;
    if (sem_init(&b->vagas, 1, (unsigned int)cap) == -1) {
        perror("sem_init vagas");
        return -1;
    }
    if (sem_init(&b->itens, 1, 0) == -1) {
        perror("sem_init itens");
        sem_destroy(&b->vagas);
        return -1;
    }
    return 0;
}

static void buffer_destruir(buffer_t *b) {
    sem_destroy(&b->vagas);
    sem_destroy(&b->itens);
}

static void processo_p1(const config_t *cfg, buffer_t *out, size_t cap, const char *arq_met) {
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
        if (buffer_inserir(out, cap, &msg, &tempo_escrita) != 0) {
            fclose(fp);
            _exit(1);
        }
    }
    fclose(fp);

    if (r < 0) {
        _exit(1);
    }

    p1_criar_msg_fim(&msg, lidos);
    if (buffer_inserir(out, cap, &msg, &tempo_escrita) != 0) {
        _exit(1);
    }

    metricas_filho_t m = {0};
    m.tempo_escrita_s = tempo_escrita;
    m.msgs = lidos;
    m.total_registros = lidos;

    if (metricas_salvar_filho(arq_met, &m) != 0) {
        _exit(1);
    }
    _exit(0);
}

static void processo_p2(buffer_t *in, buffer_t *out, size_t cap, const char *arq_met) {
    msg_t msg;
    uint64_t sem_erro = 0;
    uint64_t enviados = 0;
    double tempo_leitura = 0.0;
    double tempo_escrita = 0.0;

    while (1) {
        if (buffer_remover(in, cap, &msg, &tempo_leitura) != 0) {
            _exit(1);
        }

        if (msg.tipo == MSG_TIPO_FIM) {
            p2_completar_msg_fim(&msg, sem_erro);
            if (buffer_inserir(out, cap, &msg, &tempo_escrita) != 0) {
                _exit(1);
            }
            break;
        }

        if (p2_eh_erro(&msg)) {
            if (buffer_inserir(out, cap, &msg, &tempo_escrita) != 0) {
                _exit(1);
            }
            enviados++;
        } else {
            sem_erro++;
        }
    }

    metricas_filho_t m = {0};
    m.tempo_leitura_s = tempo_leitura;
    m.tempo_escrita_s = tempo_escrita;
    m.msgs = enviados;

    if (metricas_salvar_filho(arq_met, &m) != 0) {
        _exit(1);
    }
    _exit(0);
}

static void processo_p3(const config_t *cfg, buffer_t *in, size_t cap, const char *arq_met) {
    p3_estado_t estado;
    p3_inicializar(&estado);

    msg_t msg;
    uint64_t recebidos = 0;
    double tempo_leitura = 0.0;

    while (1) {
        if (buffer_remover(in, cap, &msg, &tempo_leitura) != 0) {
            _exit(1);
        }

        if (msg.tipo == MSG_TIPO_FIM) {
            p3_processar_fim(&estado, &msg);
            break;
        }

        p3_processar_registro(&estado, &msg, cfg->atraso_us);
        recebidos++;
    }

    p3_imprimir_resultado(&estado);

    metricas_filho_t m = {0};
    m.tempo_leitura_s = tempo_leitura;
    m.msgs = recebidos;

    if (metricas_salvar_filho(arq_met, &m) != 0) {
        _exit(1);
    }
    _exit(0);
}

static void limpar_temporarios(const char *a, const char *b, const char *c) {
    unlink(a);
    unlink(b);
    unlink(c);
}

int executar_shm(const config_t *cfg) {
    size_t cap = cfg->capacidade > 0 ? cfg->capacidade : CAPACIDADE_PADRAO;

    if (cap > (size_t)SEM_VALUE_MAX) {
        fprintf(stderr, "Capacidade acima do limite de semaforo: %zu.\n", cap);
        return 1;
    }

    /* Protege contra estouro de cap * sizeof(msg_t) + cabecalho. */
    if (cap > (SIZE_MAX - sizeof(buffer_t)) / sizeof(msg_t)) {
        fprintf(stderr, "Capacidade muito grande: %zu.\n", cap);
        return 1;
    }
    size_t tam_buf = sizeof(buffer_t) + cap * sizeof(msg_t);
    if (tam_buf > SIZE_MAX / 2) {
        fprintf(stderr, "Capacidade muito grande: %zu.\n", cap);
        return 1;
    }
    size_t tam_total = 2 * tam_buf;

    pid_t pai = getpid();
    char arq_p1[128], arq_p2[128], arq_p3[128];
    if (metricas_caminho_temp(arq_p1, sizeof(arq_p1), pai, 1) != 0 ||
        metricas_caminho_temp(arq_p2, sizeof(arq_p2), pai, 2) != 0 ||
        metricas_caminho_temp(arq_p3, sizeof(arq_p3), pai, 3) != 0) {
        fprintf(stderr, "Erro ao gerar nomes dos arquivos temporarios.\n");
        return 1;
    }

    /* Regiao compartilhada criada ANTES do fork: herdada pelos filhos. */
    void *regiao = mmap(NULL, tam_total, PROT_READ | PROT_WRITE,
                        MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (regiao == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    buffer_t *b12 = (buffer_t *)regiao;
    buffer_t *b23 = (buffer_t *)((char *)regiao + tam_buf);

    if (buffer_iniciar(b12, cap) != 0) {
        munmap(regiao, tam_total);
        return 1;
    }
    if (buffer_iniciar(b23, cap) != 0) {
        buffer_destruir(b12);
        munmap(regiao, tam_total);
        return 1;
    }

    int ret = 1;
    pid_t pids[3] = {-1, -1, -1};
    int falhou = 0;

    struct timespec t_inicio, t_fim;
    tempo_agora(&t_inicio);

    for (int i = 0; i < 3 && !falhou; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            falhou = 1;
            break;
        }
        if (pid == 0) {
            if (i == 0)      processo_p1(cfg, b12, cap, arq_p1);
            else if (i == 1) processo_p2(b12, b23, cap, arq_p2);
            else             processo_p3(cfg, b23, cap, arq_p3);
            _exit(1); /* nao alcancado */
        }
        pids[i] = pid;
    }

    /* Fork falhou no meio: encerra os ja criados antes de esperar
     * (sem par produtor/consumidor eles ficariam presos em sem_wait). */
    if (falhou) {
        for (int i = 0; i < 3; i++) {
            if (pids[i] > 0) kill(pids[i], SIGKILL);
        }
    }

    /* Espera todos; ao primeiro erro, encerra os demais (evita sem_wait eterno). */
    int vivos = 0;
    for (int i = 0; i < 3; i++) if (pids[i] > 0) vivos++;
    while (vivos > 0) {
        int st = 0;
        pid_t w = waitpid(-1, &st, 0);
        if (w < 0) {
            if (errno == EINTR) continue;
            perror("waitpid");
            falhou = 1;
            break;
        }
        for (int i = 0; i < 3; i++) {
            if (pids[i] == w) {
                pids[i] = -1;
                vivos--;
            }
        }
        if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) {
            falhou = 1;
        }
        if (falhou) {
            for (int i = 0; i < 3; i++) {
                if (pids[i] > 0) kill(pids[i], SIGKILL);
            }
        }
    }
    if (falhou) {
        for (int i = 0; i < 3; i++) {
            if (pids[i] > 0) kill(pids[i], SIGKILL);
        }
        while (waitpid(-1, NULL, 0) > 0 || errno == EINTR) { }
    }

    tempo_agora(&t_fim);

    buffer_destruir(b12);
    buffer_destruir(b23);
    munmap(regiao, tam_total);

    if (falhou) {
        limpar_temporarios(arq_p1, arq_p2, arq_p3);
        fprintf(stderr, "Falha em um dos processos da versao shm.\n");
        return 1;
    }

    metricas_filho_t mp1, mp2, mp3;
    if (metricas_carregar_filho(arq_p1, &mp1, 1) != 0 ||
        metricas_carregar_filho(arq_p2, &mp2, 1) != 0 ||
        metricas_carregar_filho(arq_p3, &mp3, 1) != 0) {
        limpar_temporarios(arq_p1, arq_p2, arq_p3);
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

    if (metricas_registrar_csv(cfg, &met) == 0) {
        ret = 0;
    }
    return ret;
}
