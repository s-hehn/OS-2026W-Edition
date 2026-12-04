
#include <stdio.h>
#include <pthread.h>
#include <time.h>


// mehrere Threads erhöhen Zähler jeweils N-Mal
// Threadzahl und N sind konfigurierbar

/* Variantens
1. absichtlich ungeschützter Zugriff als Fehlerdemonstration
2. Mutex-geschützte Erhöhung bei jedem Zugriff
3. Lokale Zähler pro Thread mit anschließender sicherer Zusammenführung
*/

#define THREADS 4
#define N 100000

int zähler = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

// variante 1
void* workerUngeschützterZugriff(void* arg){
    for (long i = 0; i<N; i++){
        zähler++;
    }
    return NULL;
}

// absichtlich ungeschützter Zugriff
void ungeschützterZugriff(){
    pthread_t threads[THREADS];
    for (int i = 0; i<THREADS; i++){
        pthread_create(&threads[i], NULL, workerUngeschützterZugriff, NULL);
    }
    for (int i = 0; i<THREADS; i++){
        pthread_join(threads[i], NULL);
    }

    printf("Ergebnis: %d, erwartet: %d\n", zähler, THREADS * N);
}

// mutex außerhalb der schleife
void* workerMutexGeschützt(void* arg){
    for (long i = 0; i<N; i++){
        pthread_mutex_lock(&lock);
        zähler++; 
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}



void mutexGeschützt(){
    pthread_t threads[THREADS];
    for (int i = 0; i<THREADS; i++){
        pthread_create(&threads[i], NULL, workerMutexGeschützt, NULL);
    }
    for (int i = 0; i<THREADS; i++){
        pthread_join(threads[i], NULL);
    }
    printf("Ergebnis: %d, erwartet: %d\n", zähler, THREADS * N);

};


// variante 3
void lokalerZähler(){
}



int main(){
    clock_t start = clock();
    mutexGeschützt();
    clock_t end = clock();
    double sekunden = (double) (end-start) / CLOCKS_PER_SEC;
    printf("CPU-Zeit: %fs\n", sekunden);
    return 0;
}