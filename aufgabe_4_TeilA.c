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
#include <stdatomic.h>

#define NUM_THREADS   10
#define ANZAHL_RUNDEN 100

atomic_int angekommen[ANZAHL_RUNDEN];
atomic_int fehler = 0; 

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t  cond;
    int count;
    int n;
} Barrier;

Barrier barrier;

int runde = 0;
/*
Jeder Thread merkt sich beim Ankommen die Rundennummer, nur der letzte erhöht sie.
While Schleife fängt spurios wakeups ab. 
*/
void barrier_wait(int id){
    pthread_mutex_lock(&barrier.lock);

    int meine_runde = runde; // merken, in welcher Runde ich angekommen bin

    barrier.count++;

    // überprüfung ob schon alle threads da sind
    // wenn ja informaier alle anderen
    if (barrier.count == barrier.n) {
        pthread_cond_broadcast(&barrier.cond);
        barrier.count = 0;
        runde += 1; // runde vorbei
    } else {
        while (runde == meine_runde){
            // warten bis zum geweckt werden
            pthread_cond_wait(&barrier.cond, &barrier.lock);
        }
    }
    pthread_mutex_unlock(&barrier.lock);
}

void *worker(void *arg){
    int id = *(int *)arg;
    unsigned int seed = 1000 + id;

    // pause der teilnehmer
    for (int t=0; t<ANZAHL_RUNDEN; t++){
        usleep(rand_r(&seed) % 5000);
        atomic_fetch_add(&angekommen[t], 1);   // vor der Barriere eintragen
        barrier_wait(id);

        // nach der Barriere: müssen alle da gewesen sein
        if (atomic_load(&angekommen[t]) != NUM_THREADS) {
            printf("FEHLER: Thread %d hat Runde %d zu früh verlassen (%d/%d)\n",
                   id, t, atomic_load(&angekommen[t]), NUM_THREADS);
            atomic_fetch_add(&fehler, 1);
        }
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

    for (int i = 0; i < NUM_THREADS; i++){
        ids[i] = i;
        pthread_create(&threads[i], NULL, worker, &ids[i]);
    }

    for (int i = 0; i < NUM_THREADS; i++){
        pthread_join(threads[i], NULL);
    }

    if (atomic_load(&fehler) == 0) {
        printf("Prüfung OK: %d Threads, %d Runden, kein Thread zu früh\n",
               NUM_THREADS, ANZAHL_RUNDEN);
    } else {
        printf("Prüfung FEHLGESCHLAGEN: %d Fehler\n", atomic_load(&fehler));
    }

    pthread_cond_destroy(&barrier.cond);
    pthread_mutex_destroy(&barrier.lock);

    return atomic_load(&fehler) == 0 ? 0 : 1;
}

