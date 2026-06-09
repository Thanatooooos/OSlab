#include "sync.h"

/* ================================================================
 *  Dining Philosophers
 *  Deadlock prevention: resource hierarchy
 *    - Odd-numbered philosophers pick up LEFT fork first
 *    - Even-numbered philosophers pick up RIGHT fork first
 * ================================================================ */

#define DP_MAX_PHILOS 10
#define DP_EAT_COUNT  4

typedef struct {
    int id;
    int eat_count;
    int think_count;
    int state;  /* 0=thinking, 1=hungry, 2=eating */
} Philosopher;

static Philosopher philosophers[DP_MAX_PHILOS];
static sem_t forks[DP_MAX_PHILOS];
static sem_t print_mutex;
static int num_philos;
static int running;
static pthread_t threads[DP_MAX_PHILOS];

static void think(int id) {
    philosophers[id].state = 0;
    sem_wait(&print_mutex);
    printf("  [哲学家 P%d] 🤔 思考中... (已进餐 %d 次)\n",
           id + 1, philosophers[id].eat_count);
    sem_post(&print_mutex);
    usleep((rand() % 500 + 200) * 1000);
}

static void eat(int id) {
    philosophers[id].state = 2;
    philosophers[id].eat_count++;
    sem_wait(&print_mutex);
    printf("  [哲学家 P%d] 🍝 正在进餐! (第 %d 次)\n",
           id + 1, philosophers[id].eat_count);
    sem_post(&print_mutex);
    usleep((rand() % 400 + 300) * 1000);
}

static void become_hungry(int id) {
    philosophers[id].state = 1;
    sem_wait(&print_mutex);
    printf("  [哲学家 P%d] 😋 饿了，等待叉子...\n", id + 1);
    sem_post(&print_mutex);
}

static void pickup_forks(int id) {
    int left = id;
    int right = (id + 1) % num_philos;

    /* Resource hierarchy: odd → left first; even → right first */
    if (id % 2 == 0) {
        /* Even: pick right first */
        sem_wait(&forks[right]);
        sem_wait(&print_mutex);
        printf("  [哲学家 P%d] 拿起右边叉子 %d\n", id + 1, right + 1);
        sem_post(&print_mutex);

        sem_wait(&forks[left]);
        sem_wait(&print_mutex);
        printf("  [哲学家 P%d] 拿起左边叉子 %d\n", id + 1, left + 1);
        sem_post(&print_mutex);
    } else {
        /* Odd: pick left first */
        sem_wait(&forks[left]);
        sem_wait(&print_mutex);
        printf("  [哲学家 P%d] 拿起左边叉子 %d\n", id + 1, left + 1);
        sem_post(&print_mutex);

        sem_wait(&forks[right]);
        sem_wait(&print_mutex);
        printf("  [哲学家 P%d] 拿起右边叉子 %d\n", id + 1, right + 1);
        sem_post(&print_mutex);
    }
}

static void putdown_forks(int id) {
    int left = id;
    int right = (id + 1) % num_philos;

    sem_post(&forks[left]);
    sem_post(&forks[right]);

    sem_wait(&print_mutex);
    printf("  [哲学家 P%d] 放下叉子 %d 和 %d\n", id + 1, left + 1, right + 1);
    sem_post(&print_mutex);
}

static void *philosopher_thread(void *arg) {
    int id = *(int *)arg;
    free(arg);

    while (running && philosophers[id].eat_count < DP_EAT_COUNT) {
        think(id);
        become_hungry(id);
        pickup_forks(id);
        eat(id);
        putdown_forks(id);
    }

    sem_wait(&print_mutex);
    printf("  [哲学家 P%d] ✅ 已完成 %d 次进餐，离开\n",
           id + 1, philosophers[id].eat_count);
    sem_post(&print_mutex);

    return NULL;
}

void run_dining_philosophers(void) {
    clear_screen();
    print_header("哲学家进餐问题");

    num_philos = get_int_input("  哲学家数量 (3-10): ", 3, DP_MAX_PHILOS);

    /* Initialize */
    running = 1;
    sem_init(&print_mutex, 0, 1);

    for (int i = 0; i < num_philos; i++) {
        philosophers[i].id = i;
        philosophers[i].eat_count = 0;
        philosophers[i].think_count = 0;
        philosophers[i].state = 0;
        sem_init(&forks[i], 0, 1);
    }

    printf("\n  ═══ 开始模拟 (%d 位哲学家, 各进餐 %d 次) ═══\n",
           num_philos, DP_EAT_COUNT);
    printf("  [策略] 资源分级法: 奇数号先左后右, 偶数号先右后左\n\n");

    /* Create threads */
    for (int i = 0; i < num_philos; i++) {
        int *id = malloc(sizeof(int));
        *id = i;
        pthread_create(&threads[i], NULL, philosopher_thread, id);
    }

    /* Wait for all */
    for (int i = 0; i < num_philos; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\n  ────────────────────────────────────────────────\n");
    printf("  模拟结束 - 进餐统计:\n");
    for (int i = 0; i < num_philos; i++) {
        printf("    P%d: %d 次\n", i + 1, philosophers[i].eat_count);
    }

    /* Cleanup */
    sem_destroy(&print_mutex);
    for (int i = 0; i < num_philos; i++) {
        sem_destroy(&forks[i]);
    }

    pause_and_continue();
}
