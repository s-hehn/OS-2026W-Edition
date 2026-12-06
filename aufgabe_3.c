
// Kontotransfers
/*
Mehrere Thredss führen Überweisungen zwischen zufällig gewählten, verschiedenen Konten aus.
Verwenden Sie ganzzahlige Guthaben und einen eigenen Mutex pro Konto.

Überweisung nur bei ausreichender Deckung
Prüfen+Kontobewegung -> geschützte Operation
Summe aller Guthaben bleibt erhalten, keins darf negativ sein
*/
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>


#define NUM_ACCOUNTS  10
#define NUM_THREADS   10
#define NUM_TRANSFERS 50
#define MAX_AMOUNT    500

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    long balance;
    pthread_mutex_t lock;
} Account;

Account accounts[NUM_ACCOUNTS];

void transfer(int from, int to, long amount) {
    
    // auswählen, welches konto immer als erstes gesperrt wird
    // dadurch wird deadlock da es eine feste reihenfolge zum sperren/entsperren gibt 
    int first  = (from < to) ? from : to;
    int second = (from < to) ? to   : from;
    pthread_mutex_lock(&accounts[first].lock);
    pthread_mutex_lock(&accounts[second].lock);

    if (accounts[from].balance >= amount){
        accounts[from].balance -= amount;
        accounts[to].balance += amount;
    } else {
        printf("Guthaben nicht ausreichend\n");
    }
    pthread_mutex_unlock(&accounts[first].lock);   
    pthread_mutex_unlock(&accounts[second].lock);
}

// transfer mit deadlock
void deadlockTransfer(int from, int to, long amount) {
    pthread_mutex_lock(&accounts[from].lock);
    if (accounts[from].balance >= amount){
        accounts[from].balance -= amount;
        pthread_mutex_unlock(&accounts[from].lock);
        
        pthread_mutex_lock(&accounts[to].lock);
        accounts[to].balance += amount;
        pthread_mutex_unlock(&accounts[to].lock);
    } else {
        printf("Guthaben nicht ausreichend\n");
        pthread_mutex_unlock(&accounts[from].lock);
    }
}

void *worker(void *arg){
    int id = *(int *)arg;
    unsigned int seed = 1000 + id;

    for (int t = 0; t < NUM_TRANSFERS; t++) {
        int from = rand_r(&seed) % NUM_ACCOUNTS;
        int to   = (from + 1 + rand_r(&seed) % (NUM_ACCOUNTS - 1)) % NUM_ACCOUNTS;
        long amount = 1 + rand_r(&seed) % MAX_AMOUNT;

        transfer(from, to, amount);
        
    }
    return NULL;
}


int main(void) {
    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];

    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].balance = 1000;
        pthread_mutex_init(&accounts[i].lock, NULL);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, worker, &ids[i]);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    long sum = 0;
    int ok = 1;

    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("Konto %d: %ld\n", i, accounts[i].balance);
        sum += accounts[i].balance;

        if (accounts[i].balance < 0) {
            printf("FEHLER: Konto %d ist negativ!\n", i);
            ok = 0;
        }
    }

    long expected = (long)NUM_ACCOUNTS * 1000;
    printf("Summe: %ld (erwartet %ld)\n", sum, expected);

    if (sum != expected) {
        printf("FEHLER: Summe stimmt nicht!\n");
        ok = 0;
    }

    printf("Invarianten: %s\n", ok ? "OK" : "VERLETZT");

    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_destroy(&accounts[i].lock);
    }

    return ok ? 0 : 1;
}