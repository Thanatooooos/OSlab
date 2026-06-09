#include "sync.h"

/* ================================================================
 *  Reader-Writer Problem
 *  Mode 1: Reader-priority (writers may starve)
 *  Mode 2: Writer-priority (readers may starve)
 * ================================================================ */

#define RW_NUM_READERS   5
#define RW_NUM_WRITERS   2
#define RW_OPS_PER_THREAD 3

typedef struct {
    int shared_data;
    int read_count;
    int write_count;
    sem_t rw_mutex;     /* Protects shared data */
    sem_t mutex;        /* Protects read_count */
    sem_t w_mutex;      /* Writer priority: protects write_count */
    sem_t try_read;     /* Writer priority: blocks new readers */
    int mode;           /* 1 = reader-priority, 2 = writer-priority */
    int running;
} RWState;

static RWState rw_state;

static void *reader_thread(void *arg) {
    int id = *(int *)arg;
    free(arg);

    for (int i = 0; i < RW_OPS_PER_THREAD; i++) {
        usleep((rand() % 300 + 50) * 1000); /* Think */

        if (rw_state.mode == 2) {
            /* Writer priority: wait on try_read first */
            sem_wait(&rw_state.try_read);
        }

        sem_wait(&rw_state.mutex);
        rw_state.read_count++;
        if (rw_state.read_count == 1) {
            sem_wait(&rw_state.rw_mutex);  /* First reader locks */
        }
        sem_post(&rw_state.mutex);

        if (rw_state.mode == 2) {
            sem_post(&rw_state.try_read);
        }

        /* Reading */
        printf("  [读者 R%d] 读取数据 = %d (当前读者数: %d)\n",
               id, rw_state.shared_data, rw_state.read_count);
        usleep((rand() % 200 + 50) * 1000);

        sem_wait(&rw_state.mutex);
        rw_state.read_count--;
        if (rw_state.read_count == 0) {
            sem_post(&rw_state.rw_mutex);  /* Last reader unlocks */
        }
        sem_post(&rw_state.mutex);
    }
    return NULL;
}

static void *writer_thread(void *arg) {
    int id = *(int *)arg;
    free(arg);

    for (int i = 0; i < RW_OPS_PER_THREAD; i++) {
        usleep((rand() % 500 + 100) * 1000); /* Think */

        if (rw_state.mode == 2) {
            /* Writer priority */
            sem_wait(&rw_state.w_mutex);
            rw_state.write_count++;
            if (rw_state.write_count == 1) {
                sem_wait(&rw_state.try_read);  /* First writer blocks readers */
            }
            sem_post(&rw_state.w_mutex);
        }

        sem_wait(&rw_state.rw_mutex);

        /* Writing */
        rw_state.shared_data = rand() % 1000;
        printf("  [写者 W%d] 写入数据 = %d\n", id, rw_state.shared_data);
        usleep((rand() % 300 + 100) * 1000);

        sem_post(&rw_state.rw_mutex);

        if (rw_state.mode == 2) {
            sem_wait(&rw_state.w_mutex);
            rw_state.write_count--;
            if (rw_state.write_count == 0) {
                sem_post(&rw_state.try_read);  /* Last writer releases readers */
            }
            sem_post(&rw_state.w_mutex);
        }
    }
    return NULL;
}

void run_reader_writer(void) {
    clear_screen();
    print_header("读者—写者问题");

    printf("  [1] 读者优先 (写者可能饥饿)\n");
    printf("  [2] 写者优先 (读者可能饥饿)\n");

    int mode = get_int_input("\n  请选择模式: ", 1, 2);

    int num_readers = get_int_input("  读者数量 (1-10): ", 1, 10);
    int num_writers = get_int_input("  写者数量 (1-5): ", 1, 5);

    rw_state.shared_data = 0;
    rw_state.read_count = 0;
    rw_state.write_count = 0;
    rw_state.mode = mode;
    rw_state.running = 1;

    sem_init(&rw_state.rw_mutex, 0, 1);
    sem_init(&rw_state.mutex, 0, 1);
    sem_init(&rw_state.w_mutex, 0, 1);
    sem_init(&rw_state.try_read, 0, 1);

    printf("\n  ═══ 开始模拟 (%s优先, 各线程 %d 次操作) ═══\n\n",
           mode == 1 ? "读者" : "写者", RW_OPS_PER_THREAD);

    pthread_t readers[10];
    pthread_t writers[5];

    for (int i = 0; i < num_readers; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&readers[i], NULL, reader_thread, id);
    }

    for (int i = 0; i < num_writers; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&writers[i], NULL, writer_thread, id);
    }

    for (int i = 0; i < num_readers; i++) pthread_join(readers[i], NULL);
    for (int i = 0; i < num_writers; i++) pthread_join(writers[i], NULL);

    printf("\n  ────────────────────────────────────────────────\n");
    printf("  模拟结束\n");

    sem_destroy(&rw_state.rw_mutex);
    sem_destroy(&rw_state.mutex);
    sem_destroy(&rw_state.w_mutex);
    sem_destroy(&rw_state.try_read);

    pause_and_continue();
}
