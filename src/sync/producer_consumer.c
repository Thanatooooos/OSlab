#include "sync.h"

/* ================================================================
 *  Producer-Consumer with Bounded Buffer
 * ================================================================ */

#define PC_BUF_SIZE 16
#define PC_MAX_PRODS 8
#define PC_MAX_CONS 8
#define PC_ITEMS_PER_PRODUCER 5

typedef struct {
    int buffer[PC_BUF_SIZE];
    int in;
    int out;
    int count;
    int buf_size;
    sem_t empty;
    sem_t full;
    sem_t mutex;
    int running;             /* 1 = still producing, 0 = production done */
    int items_produced;
    int items_consumed;
    int total_to_produce;    /* num_producers * PC_ITEMS_PER_PRODUCER */
} PCBuf;

static PCBuf pc_buf;

static void *producer_thread(void *arg) {
    int id = *(int *)arg;
    free(arg);

    for (int i = 0; i < PC_ITEMS_PER_PRODUCER; i++) {
        /* Simulate production time */
        usleep((rand() % 500 + 100) * 1000);

        sem_wait(&pc_buf.empty);
        sem_wait(&pc_buf.mutex);

        /* Critical section: produce item */
        int item = rand() % 1000;
        pc_buf.buffer[pc_buf.in] = item;
        printf("  [生产者 P%d] 生产了物品 %d → 缓冲区[%d]  (库存: %d/%d)\n",
               id, item, pc_buf.in, pc_buf.count + 1, pc_buf.buf_size);
        pc_buf.in = (pc_buf.in + 1) % pc_buf.buf_size;
        pc_buf.count++;
        pc_buf.items_produced++;

        sem_post(&pc_buf.mutex);
        sem_post(&pc_buf.full);
    }

    /* Check if all producers are done */
    sem_wait(&pc_buf.mutex);
    if (pc_buf.items_produced >= pc_buf.total_to_produce) {
        pc_buf.running = 0;
    }
    sem_post(&pc_buf.mutex);

    return NULL;
}

static void *consumer_thread(void *arg) {
    int id = *(int *)arg;
    free(arg);

    while (1) {
        sem_wait(&pc_buf.full);
        sem_wait(&pc_buf.mutex);

        /* Check exit condition: production stopped AND buffer empty */
        if (!pc_buf.running && pc_buf.count == 0) {
            sem_post(&pc_buf.mutex);
            /* Wake up the next consumer that may be waiting */
            sem_post(&pc_buf.full);
            break;
        }

        /* Critical section: consume item */
        int item = pc_buf.buffer[pc_buf.out];
        printf("  [消费者 C%d] 消费了物品 %d ← 缓冲区[%d]  (库存: %d/%d)\n",
               id, item, pc_buf.out, pc_buf.count - 1, pc_buf.buf_size);
        pc_buf.out = (pc_buf.out + 1) % pc_buf.buf_size;
        pc_buf.count--;
        pc_buf.items_consumed++;

        sem_post(&pc_buf.mutex);
        sem_post(&pc_buf.empty);
    }
    return NULL;
}

void run_producer_consumer(void) {
    clear_screen();
    print_header("生产者—消费者问题");

    int num_producers = get_int_input("  生产者数量 (1-8): ", 1, PC_MAX_PRODS);
    int num_consumers = get_int_input("  消费者数量 (1-8): ", 1, PC_MAX_CONS);
    int buf_size = get_int_input("  缓冲区大小 (1-16): ", 1, PC_BUF_SIZE);

    /* Initialize shared state */
    pc_buf.in = 0;
    pc_buf.out = 0;
    pc_buf.count = 0;
    pc_buf.buf_size = buf_size;
    pc_buf.items_produced = 0;
    pc_buf.items_consumed = 0;
    pc_buf.running = 1;
    pc_buf.total_to_produce = num_producers * PC_ITEMS_PER_PRODUCER;

    sem_init(&pc_buf.empty, 0, buf_size);
    sem_init(&pc_buf.full, 0, 0);
    sem_init(&pc_buf.mutex, 0, 1);

    printf("\n  ═══ 开始模拟 (缓冲区大小=%d, %d个生产者各%d次, %d个消费者) ═══\n\n",
           buf_size, num_producers, PC_ITEMS_PER_PRODUCER, num_consumers);

    pthread_t producers[PC_MAX_PRODS];
    pthread_t consumers[PC_MAX_CONS];

    /* Create threads */
    for (int i = 0; i < num_producers; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&producers[i], NULL, producer_thread, id);
    }

    for (int i = 0; i < num_consumers; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&consumers[i], NULL, consumer_thread, id);
    }

    /* Wait for all producers to finish */
    for (int i = 0; i < num_producers; i++) pthread_join(producers[i], NULL);

    /* Wake up all blocked consumers so they can check the exit condition */
    for (int i = 0; i < num_consumers; i++) {
        sem_post(&pc_buf.full);
    }

    /* Wait for all consumers to finish */
    for (int i = 0; i < num_consumers; i++) pthread_join(consumers[i], NULL);

    printf("\n  ────────────────────────────────────────────────\n");
    printf("  模拟结束\n");
    printf("  总生产: %d  总消费: %d  缓冲区剩余: %d\n",
           pc_buf.items_produced, pc_buf.items_consumed, pc_buf.count);

    sem_destroy(&pc_buf.empty);
    sem_destroy(&pc_buf.full);
    sem_destroy(&pc_buf.mutex);

    pause_and_continue();
}
