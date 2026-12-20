#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <limits.h>
#include <ctype.h>

#define MAX_ELEMENTS 100000
#define MAX_THREADS 10
#define MAX_CAPACITY 1000

typedef struct {
    int *data;
    int capacity, front, rear, count;
    int closed;
    pthread_mutex_t mutex;
    pthread_cond_t not_full, not_empty;
} Buffer;

typedef struct {
    const int *values;
    int start, end;
} ProducerArgs;

typedef struct {
    int count;
    long long sum;
} Result;

static Buffer buffer;

/* Read one positive integer without overflowing int. */
static int readInteger(int limit){
    int ch, number = 0;
    do{
        ch = getchar();
    }while(isspace(ch));

    while(ch >= '0' && ch <= '9'){
        int digit = ch - '0';
        if(number > limit / 10 || (number == limit / 10 && digit > limit % 10))
            return 0;
        number = number * 10 + digit;
        ch = getchar();
    }
    if(ch != EOF && !isspace(ch))
        return 0;
    return number;
}

static int initializeBuffer(int capacity){
    buffer.data = malloc(capacity * sizeof(int));
    if(buffer.data == NULL)
        return 0;

    buffer.capacity = capacity;
    buffer.front = buffer.rear = buffer.count = 0;
    buffer.closed = 0;

    if(pthread_mutex_init(&buffer.mutex, NULL) != 0)
        goto freeData;
    if(pthread_cond_init(&buffer.not_full, NULL) != 0)
        goto destroyMutex;
    if(pthread_cond_init(&buffer.not_empty, NULL) != 0)
        goto destroyNotFull;
    return 1;

destroyNotFull:
    pthread_cond_destroy(&buffer.not_full);
destroyMutex:
    pthread_mutex_destroy(&buffer.mutex);
freeData:
    free(buffer.data);
    return 0;
}

static void insert(int value){
    pthread_mutex_lock(&buffer.mutex);
    while(buffer.count == buffer.capacity)
        pthread_cond_wait(&buffer.not_full, &buffer.mutex);

    buffer.data[buffer.rear] = value;
    buffer.rear = (buffer.rear + 1) % buffer.capacity;
    buffer.count++;

    pthread_cond_signal(&buffer.not_empty);
    pthread_mutex_unlock(&buffer.mutex);
}

/* Zero means the buffer is closed and empty. All input values are positive. */
static int removeItem(void){
    pthread_mutex_lock(&buffer.mutex);
    while(buffer.count == 0 && !buffer.closed)
        pthread_cond_wait(&buffer.not_empty, &buffer.mutex);

    if(buffer.count == 0){
        pthread_mutex_unlock(&buffer.mutex);
        return 0;
    }

    int value = buffer.data[buffer.front];
    buffer.front = (buffer.front + 1) % buffer.capacity;
    buffer.count--;

    pthread_cond_signal(&buffer.not_full);
    pthread_mutex_unlock(&buffer.mutex);
    return value;
}

static void *produce(void *arg){
    ProducerArgs *part = arg;
    for(int i = part->start; i < part->end; i++)
        insert(part->values[i]);
    return NULL;
}

static void *consume(void *arg){
    Result *result = arg;
    int value;
    while((value = removeItem()) != 0){
        result->count++;
        result->sum += value;
    }
    return NULL;
}

static void closeBuffer(void){
    pthread_mutex_lock(&buffer.mutex);
    buffer.closed = 1;
    pthread_cond_broadcast(&buffer.not_empty);
    pthread_mutex_unlock(&buffer.mutex);
}

static void destroyBuffer(void){
    pthread_cond_destroy(&buffer.not_empty);
    pthread_cond_destroy(&buffer.not_full);
    pthread_mutex_destroy(&buffer.mutex);
    free(buffer.data);
}

int main(void){
    int n = readInteger(MAX_ELEMENTS);
    int p = readInteger(MAX_THREADS);
    int c = readInteger(MAX_THREADS);
    int capacity = readInteger(MAX_CAPACITY);
    if(!n || !p || !c || !capacity){
        puts("Invalid input");
        return 1;
    }

    int *values = malloc(n * sizeof(int));
    if(values == NULL){
        puts("Memory allocation failed");
        return 1;
    }
    for(int i = 0; i < n; i++){
        values[i] = readInteger(INT_MAX);
        if(values[i] == 0){
            puts("Invalid input");
            free(values);
            return 1;
        }
    }

    if(!initializeBuffer(capacity)){
        puts("Buffer initialization failed");
        free(values);
        return 1;
    }

    pthread_t producers[MAX_THREADS], consumers[MAX_THREADS];
    ProducerArgs parts[MAX_THREADS];
    Result results[MAX_THREADS] = {0};
    int consumersStarted = 0, producersStarted = 0;

    /* Start consumers first so a producer can always make progress. */
    for(int i = 0; i < c; i++){
        if(pthread_create(&consumers[i], NULL, consume, &results[i]) != 0)
            break;
        consumersStarted++;
    }

    if(consumersStarted == c){
        for(int i = 0; i < p; i++){
            /* Adjacent ranges share a boundary, with the end excluded. */
            parts[i].values = values;
            parts[i].start = i * n / p;
            parts[i].end = (i + 1) * n / p;
            if(pthread_create(&producers[i], NULL, produce, &parts[i]) != 0)
                break;
            producersStarted++;
        }
    }

    for(int i = 0; i < producersStarted; i++)
        pthread_join(producers[i], NULL);

    /* No more inserts. Wake all consumers to drain the queue and exit. */
    closeBuffer();
    for(int i = 0; i < consumersStarted; i++)
        pthread_join(consumers[i], NULL);

    destroyBuffer();
    free(values);
    if(consumersStarted != c || producersStarted != p){
        puts("Thread creation failed");
        return 1;
    }

    int total = 0;
    long long sum = 0;
    for(int i = 0; i < c; i++){
        total += results[i].count;
        sum += results[i].sum;
    }
    printf("Total elements consumed: %d\n", total);
    printf("Sum of elements: %lld\n", sum);
    return 0;
}
