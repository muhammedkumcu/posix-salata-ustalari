#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define END_MARK ((Ingredient)-1)

typedef enum { YAG, TUZ, LIMON, SEBZE } Ingredient;

typedef struct {
    Ingredient* buffer;
    int capacity;
    sem_t mutex;
    sem_t items;
} Pool;

int init_pool(Pool* p, int capacity) {
    if (capacity < 2) return -1;
    p->capacity = capacity;
    p->buffer = malloc(sizeof(Ingredient) * capacity);
    if (!p->buffer) { perror("malloc"); exit(EXIT_FAILURE); }
    for (int i = 0; i < capacity; i++) p->buffer[i] = END_MARK;
    sem_init(&p->mutex, 0, 1);
    sem_init(&p->items, 0, 0);
    return 0;
}

void destroy_pool(Pool* p) {
    sem_destroy(&p->mutex);
    sem_destroy(&p->items);
    free(p->buffer);
}

void put_ingredient(Pool* p, Ingredient ing) {
    sem_wait(&p->mutex);
    for (int i = 0; i < p->capacity; i++) {
        if (p->buffer[i] == END_MARK) {
            p->buffer[i] = ing;
            break;
        }
    }
    sem_post(&p->mutex);
    sem_post(&p->items);
}

Ingredient get_ingredient(Pool* p) {
    sem_wait(&p->items);
    sem_wait(&p->mutex);
    Ingredient ing = p->buffer[0];
    for (int i = 1; i < p->capacity; i++) p->buffer[i-1] = p->buffer[i];
    p->buffer[p->capacity-1] = END_MARK;
    sem_post(&p->mutex);
    return ing;
}

const char* str_ingredient(Ingredient ing) {
    switch (ing) {
        case YAG:   return "yağ";
        case TUZ:   return "tuz";
        case LIMON: return "limon";
        case SEBZE: return "sebze";
        default:    return "end";
    }
}

typedef struct {
    int id;
    Ingredient own1, own2;
    Pool* pool;
    sem_t ready_sem;
} Ustaci;

Ingredient last1, last2;
sem_t done_sem;

int parse_instruction(const char* line, Ingredient* out1, Ingredient* out2) {
    if (strlen(line) < 2) return -1;
    char a = line[0], b = line[1];
    Ingredient i1 = (a == 'Y' ? YAG : a == 'T' ? TUZ : a == 'L' ? LIMON : a == 'S' ? SEBZE : -1);
    Ingredient i2 = (b == 'Y' ? YAG : b == 'T' ? TUZ : b == 'L' ? LIMON : b == 'S' ? SEBZE : -1);
    if (i1 < 0 || i2 < 0 || i1 == i2) return -1;
    *out1 = i1; *out2 = i2;
    return 0;
}

void* ustaci_routine(void* arg) {
    Ustaci* u = (Ustaci*)arg;
    srand(time(NULL) ^ (u->id << 8));
    printf("usta%d %s ve %s için bekliyor.\n",
           u->id,
           str_ingredient(u->own1),
           str_ingredient(u->own2));
    while (1) {
        sem_wait(&u->ready_sem);
        if (last1 == END_MARK && last2 == END_MARK) break;
        if ((last1 != u->own1 && last1 != u->own2) &&
            (last2 != u->own1 && last2 != u->own2)) {

            Ingredient a = get_ingredient(u->pool);
            printf("usta%d %s aldı.\n", u->id, str_ingredient(a));
            Ingredient b = get_ingredient(u->pool);
            printf("usta%d %s aldı.\n", u->id, str_ingredient(b));

            printf("usta%d salatayı hazırlıyor.\n", u->id);
            sleep((rand() % 5) + 1);

            printf("usta%d salatayı toptancıya teslim etti.\n", u->id);
            sem_post(&done_sem);

            printf("usta%d %s ve %s için bekliyor.\n",
                   u->id,
                   str_ingredient(u->own1),
                   str_ingredient(u->own2));
        }
    }
    return NULL;
}

void toptanci_loop(const char* filepath, Ustaci ustacilar[], int count, Pool* pool) {
    FILE* f = fopen(filepath, "r");
    if (!f) { perror("fopen"); exit(EXIT_FAILURE); }

    int lines = 0;
    char buf[32];
    while (fgets(buf, sizeof buf, f)) lines++;
    if (lines < 10) {
        fprintf(stderr, "Hata: en az 10 satır gerekli\n");
        exit(EXIT_FAILURE);
    }
    rewind(f);

    while (fgets(buf, sizeof buf, f)) {
        Ingredient i1, i2;
        if (parse_instruction(buf, &i1, &i2) != 0) continue;

        last1 = i1; last2 = i2;
        printf("toptancı %s ve %s teslim ediyor.\n",
               str_ingredient(i1), str_ingredient(i2));

        put_ingredient(pool, i1);
        put_ingredient(pool, i2);
        for (int j = 0; j < count; j++) sem_post(&ustacilar[j].ready_sem);

        printf("toptancı salatayı bekliyor.\n");
        sem_wait(&done_sem);
        printf("toptancı salatayı aldı ve satmaya gitti.\n");
    }

    last1 = last2 = END_MARK;
    for (int j = 0; j < count; j++) sem_post(&ustacilar[j].ready_sem);
    fclose(f);
}

int main(int argc, char* argv[]) {
    if (argc != 3 || strcmp(argv[1], "-i") != 0) {
        fprintf(stderr, "Kullanim: %s -i <talimat_dosyasi>\n", argv[0]);
        return EXIT_FAILURE;
    }

    Pool pool;
    if (init_pool(&pool, 10) != 0) { perror("init_pool"); return EXIT_FAILURE; }

    sem_init(&done_sem, 0, 0);
    Ustaci ustacilar[6];
    pthread_t threads[6];

    Ingredient combos[6][2] = {
        {YAG, TUZ}, {YAG, SEBZE}, {YAG, LIMON},
        {TUZ, SEBZE}, {TUZ, LIMON}, {SEBZE, LIMON}
    };

    for (int i = 0; i < 6; i++) {
        ustacilar[i].id = i + 1;
        ustacilar[i].own1 = combos[i][0];
        ustacilar[i].own2 = combos[i][1];
        ustacilar[i].pool = &pool;
        sem_init(&ustacilar[i].ready_sem, 0, 0);
        pthread_create(&threads[i], NULL, ustaci_routine, &ustacilar[i]);
    }

    toptanci_loop(argv[2], ustacilar, 6, &pool);

    for (int i = 0; i < 6; i++) {
        pthread_join(threads[i], NULL);
        sem_destroy(&ustacilar[i].ready_sem);
    }
    sem_destroy(&done_sem);
    destroy_pool(&pool);
    return 0;
}
