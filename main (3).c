#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct {
    int rounds_left;      /* сколько туров осталось сыграть */
    int score1, score2;   /* текущие очки игроков */
    long long count;      /* число экспериментов для этого потока */
    uint64_t seed;        /* начальное значение ГПСЧ потока */
} task_t;

static long long g_win1 = 0, g_win2 = 0, g_draw = 0;
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

/* xorshift64* — свой ГПСЧ у каждого потока, без общего состояния */
static inline uint64_t rng_next(uint64_t *s) {
    uint64_t x = *s;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    *s = x;
    return x * 2685821657736338717ULL;
}

static inline int roll_die(uint64_t *s) {
    return (int)((rng_next(s) >> 33) % 6) + 1;
}

static uint64_t splitmix64(uint64_t *x) {
    uint64_t z = (*x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static void *worker(void *arg) {
    task_t *t = (task_t *)arg;
    uint64_t s = t->seed ? t->seed : 1;
    long long w1 = 0, w2 = 0, d = 0;

    for (long long i = 0; i < t->count; i++) {
        int a = t->score1, b = t->score2;
        for (int r = 0; r < t->rounds_left; r++) {
            a += roll_die(&s) + roll_die(&s);
            b += roll_die(&s) + roll_die(&s);
        }
        if (a > b) w1++; else if (b > a) w2++; else d++;
    }

    /* критическая секция: объединение локальных результатов */
    pthread_mutex_lock(&g_mutex);
    g_win1 += w1; g_win2 += w2; g_draw += d;
    pthread_mutex_unlock(&g_mutex);
    return NULL;
}

static int parse_ll(const char *s, long long *out) {
    char *end;
    long long v = strtoll(s, &end, 10);
    if (*s == '\0' || *end != '\0') return -1;
    *out = v;
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 7) {
        fprintf(stderr,
            "Использование: %s <потоков> <K> <тур> <очки1> <очки2> <опытов> [seed]\n"
            "  потоков — максимальное число одновременно работающих потоков\n"
            "  K       — число бросков (туров) в игре\n"
            "  тур     — номер текущего тура (1..K), сыграно тур-1\n"
            "  очки1/2 — суммарные очки игроков на данный момент\n"
            "  опытов  — число экспериментов\n", argv[0]);
        return 1;
    }
    long long threads, K, tour, s1, s2, N, seed = 0;
    if (parse_ll(argv[1], &threads) || parse_ll(argv[2], &K) ||
        parse_ll(argv[3], &tour) || parse_ll(argv[4], &s1) ||
        parse_ll(argv[5], &s2) || parse_ll(argv[6], &N) ||
        (argc > 7 && parse_ll(argv[7], &seed))) {
        fprintf(stderr, "Ошибка: аргументы должны быть целыми числами\n");
        return 1;
    }
    if (threads < 1 || K < 1 || tour < 1 || tour > K + 1 || s1 < 0 || s2 < 0 || N < 1) {
        fprintf(stderr, "Ошибка: некорректные значения аргументов\n");
        return 1;
    }
    if (threads > N) threads = N;

    int rounds_left = (int)(K - tour + 1);
    if (argc <= 7) {
        struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
        seed = ts.tv_nsec ^ ((long long)ts.tv_sec << 20);
    }

    pthread_t *tid = malloc(sizeof(pthread_t) * threads);
    task_t *tasks = malloc(sizeof(task_t) * threads);
    if (!tid || !tasks) { perror("malloc"); return 1; }

    uint64_t sm = (uint64_t)seed;
    long long base = N / threads, rem = N % threads;

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    long long started = 0;
    for (long long i = 0; i < threads; i++) {
        tasks[i] = (task_t){ rounds_left, (int)s1, (int)s2,
                             base + (i < rem ? 1 : 0), splitmix64(&sm) };
        if (pthread_create(&tid[i], NULL, worker, &tasks[i]) != 0) {
            perror("pthread_create");
            break;
        }
        started++;
    }
    for (long long i = 0; i < started; i++) pthread_join(tid[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &t1);
    double el = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;

    long long total = g_win1 + g_win2 + g_draw;
    printf("Потоков: %lld, опытов: %lld, осталось туров: %d\n", threads, total, rounds_left);
    printf("Победа игрока 1: %.4f%%\n", 100.0 * g_win1 / total);
    printf("Победа игрока 2: %.4f%%\n", 100.0 * g_win2 / total);
    printf("Ничья:           %.4f%%\n", 100.0 * g_draw / total);
    printf("Время: %.4f с\n", el);

    free(tid); free(tasks);
    return 0;
}
