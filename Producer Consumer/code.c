#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

int *buffer;
int front = -1, rear = -1;
int capacity, size = 0;

int *arr;
int indx = 0;

int totalProduced = 0;
int totalConsumed = 0;

long long sum = 0;

pthread_mutex_t lock;
pthread_cond_t not_full, not_empty;

int *InitializeBuffer(int cap) {

    int *temp = malloc(cap * sizeof(int));

    if (!temp) return NULL;

    capacity = cap;

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);

    return temp;
}

void insert(int data) {

    rear = (rear + 1) % capacity;

    buffer[rear] = data;

    if (front == -1)
        front = rear;

    size++;
}

int delete() {

    int val = buffer[front];

    size--;

    if (size == 0) {
        front = rear = -1;
    }
    else {
        front = (front + 1) % capacity;
    }

    return val;
}

void *produce(void *arg) {

    int n = *(int *)arg;

    while (1) {

        pthread_mutex_lock(&lock);

        while (size == capacity && totalProduced < n) {
            pthread_cond_wait(&not_full, &lock);
        }

        if (totalProduced >= n) {
            pthread_cond_broadcast(&not_full);
            pthread_cond_broadcast(&not_empty);

            pthread_mutex_unlock(&lock);
            break;
        }

        insert(arr[indx]);

        indx++;
        totalProduced++;

        pthread_cond_signal(&not_empty);

        pthread_mutex_unlock(&lock);
    }

    return NULL;
}

void *consume(void *arg) {

    int n = *(int *)arg;

    while (1) {

        pthread_mutex_lock(&lock);

        while (size == 0 && totalProduced < n) {
            pthread_cond_wait(&not_empty, &lock);
        }

        if (size == 0 && totalProduced == n) {
            pthread_cond_broadcast(&not_full);

            pthread_mutex_unlock(&lock);
            break;
        }

        int val = delete();

        sum += val;
        totalConsumed++;

        pthread_cond_signal(&not_full);

        pthread_mutex_unlock(&lock);
    }

    return NULL;
}

void destroyBuffer() {

    free(buffer);
    free(arr);

    pthread_mutex_destroy(&lock);

    pthread_cond_destroy(&not_empty);
    pthread_cond_destroy(&not_full);
}

int main() {

    int n, p, c, s;

    if (scanf("%d %d %d %d", &n, &p, &c, &s) != 4 ||
        n < 1 || n > 100000 ||
        p < 1 || p > 10 ||
        c < 1 || c > 10 ||
        s < 1 || s > 1000) {

        printf("Invalid input\n");
        return 0;
    }

    arr = malloc(n * sizeof(int));

    if (!arr) {
        printf("Error: Memory allocation failed\n");
        return 0;
    }

    for (int i = 0; i < n; i++) {

        int val;

        if (scanf("%d", &val) != 1 || val < 0) {
            printf("Invalid input\n");
            free(arr);
            return 0;
        }

        arr[i] = val;
    }

    buffer = InitializeBuffer(s);

    if (!buffer) {
        printf("Error: Memory allocation failed\n");
        free(arr);
        return 0;
    }

    pthread_t producer[p];
    pthread_t consumer[c];

    for (int i = 0; i < p; i++) {
        pthread_create(&producer[i], NULL, produce, &n);
    }

    for (int i = 0; i < c; i++) {
        pthread_create(&consumer[i], NULL, consume, &n);
    }

    for (int i = 0; i < p; i++) {
        pthread_join(producer[i], NULL);
    }

    for (int i = 0; i < c; i++) {
        pthread_join(consumer[i], NULL);
    }

    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", sum);

    destroyBuffer();

    return 0;
}