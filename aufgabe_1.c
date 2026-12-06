#include <stdio.h>
#include <pthread.h>
#include <time.h>


// mehrere Threads erhöhen Zähler jeweils N-Mal
// Threadzahl und N sind konfigurierbar

/* Varianten
1. absichtlich ungeschützter Zugriff als Fehlerdemonstration
2. Mutex-geschützte Erhöhung bei jedem Zugriff
3. Lokale Zähler pro Thread mit anschließender sicherer Zusammenführung
*/

int zähler = 0;
long n;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;


// Hilfsfunktion: Zeit zwischen start und ende in Sekunden
double zeitDifferenz(struct timespec start, struct timespec ende){
    return (ende.tv_sec - start.tv_sec) + (ende.tv_nsec - start.tv_nsec) / 1e9;
}

// variante 1
void* workerUngeschützterZugriff(void* arg){
    for (long i = 0; i<n; i++){
        zähler++;
    }
    return NULL;
}

// absichtlich ungeschützter Zugriff
void ungeschützterZugriff(int anzahlThreads, long anzahlN){
    zähler = 0;
    n = anzahlN;

    struct timespec start, ende;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t threads[anzahlThreads];
    for (int i = 0; i<anzahlThreads; i++){
        pthread_create(&threads[i], NULL, workerUngeschützterZugriff, NULL);
    }
    for (int i = 0; i<anzahlThreads; i++){
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &ende);

    printf("Threads: %d, N: %ld -> Ergebnis: %d, erwartet: %ld, Zeit: %f s\n",
           anzahlThreads, anzahlN, zähler, anzahlThreads * anzahlN,
           zeitDifferenz(start, ende));
}


// variante 2
void* workerMutexGeschützt(void* arg){
    for (long i = 0; i<n; i++){
        pthread_mutex_lock(&lock);
        zähler++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void mutexGeschützt(int anzahlThreads, long anzahlN){
    zähler = 0;
    n = anzahlN;

    struct timespec start, ende;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t threads[anzahlThreads];
    for (int i = 0; i<anzahlThreads; i++){
        pthread_create(&threads[i], NULL, workerMutexGeschützt, NULL);
    }
    for (int i = 0; i<anzahlThreads; i++){
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &ende);

    printf("Threads: %d, N: %ld -> Ergebnis: %d, erwartet: %ld, Zeit: %f s\n",
           anzahlThreads, anzahlN, zähler, anzahlThreads * anzahlN,
           zeitDifferenz(start, ende));
}


// variante 3
void* workerLokalerZähler(void* arg){
    int lokaler_zähler = 0;
    for (long i = 0; i<n; i++){
        lokaler_zähler++;
    }

    pthread_mutex_lock(&lock);
    zähler += lokaler_zähler;   // sichere Zusammenführung
    pthread_mutex_unlock(&lock);

    return NULL;
}

void lokalerZähler(int anzahlThreads, long anzahlN){
    zähler = 0;
    n = anzahlN;

    struct timespec start, ende;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t threads[anzahlThreads];
    for (int i = 0; i<anzahlThreads; i++){
        pthread_create(&threads[i], NULL, workerLokalerZähler, NULL);
    }
    for (int i = 0; i<anzahlThreads; i++){
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &ende);

    printf("Threads: %d, N: %ld -> Ergebnis: %d, erwartet: %ld, Zeit: %f s\n",
           anzahlThreads, anzahlN, zähler, anzahlThreads * anzahlN,
           zeitDifferenz(start, ende));
}


int main(){
    int threadWerte[] = {1, 2, 4, 8};
    long nWerte[] = {1000, 10000, 100000};

    printf("Variante 1: ungeschützt\n");
    for (int t = 0; t<4; t++){
        for (int k = 0; k<3; k++){
            ungeschützterZugriff(threadWerte[t], nWerte[k]);
        }
    }

    printf("\nVariante 2: Mutex\n");
    for (int t = 0; t<4; t++){
        for (int k = 0; k<3; k++){
            mutexGeschützt(threadWerte[t], nWerte[k]);
        }
    }

    printf("\nVariante 3: lokaler Zähler\n");
    for (int t = 0; t<4; t++){
        for (int k = 0; k<3; k++){
            lokalerZähler(threadWerte[t], nWerte[k]);
        }
    }

    return 0;
}