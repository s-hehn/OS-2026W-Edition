// barriere für feste teilnehmerzahl

/*
mutex und bedingungsvariable für eine feste positive teilnehmerzahl
kein thread darf runde verlassen bevor alle teilnehmer angenommen sind

wiederverwendbarkeit derselben barriere über viele runden

teste:
- viele kurze Runden
- ungleich schnelle Teilnehmer
- ein einzelner Teilnehmer

*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define NUM_THREADS   5
#define ANZAHL_RUNDEN 5

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t  cond;
    int count;
    int n;
} Barrier;

Barrier barrier;

int runde = 0;

void barrier_wait(int id){
    pthread_mutex_lock(&barrier.lock);

    barrier.count++;
    printf("Thread %d angekommen (%d/%d) Runde: %d\n", id, barrier.count, barrier.n, runde);

    if (barrier.count == barrier.n) {
        pthread_cond_broadcast(&barrier.cond);
        barrier.count = 0;
        runde += 1;
    } else {
        pthread_cond_wait(&barrier.cond, &barrier.lock);
    }

    pthread_mutex_unlock(&barrier.lock);
}

void *worker(void *arg){
    int id = *(int *)arg;
    unsigned int seed = 1000 + id;

    // pause der teilnehmer
    for (int t=0; t<ANZAHL_RUNDEN; t++){
        usleep(rand_r(&seed) % 5000);
        barrier_wait(id);
    }
    return NULL;


    for (int t=0; t<ANZAHL_RUNDEN; t++){
        barrier_wait(id);
    }

    return NULL;

}

int main(void){
    pthread_mutex_init(&barrier.lock, NULL);
    pthread_cond_init(&barrier.cond, NULL);
    barrier.count = 0;
    barrier.n = NUM_THREADS;

    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];


    for (int i=0; i<NUM_THREADS; i++){
        ids[i] = i;
        pthread_create(&threads[i], NULL, worker, &ids[i]);
    }

    for (int i=0; i<NUM_THREADS; i++){
        pthread_join(threads[i], NULL);
    }



    return 0;

}