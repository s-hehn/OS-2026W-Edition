
#include <stdio.h>
#include <pthread.h>

// mehrere Threads erhöhen Zähler jeweils N-Mal
// Threadzahl und N sind konfigurierbar

/* Varianten
1. absichtlich ungeschützter Zugriff als Fehlerdemonstration
2. Mutex-geschützte Erhöhung bei jedem Zugriff
3. Lokale Zähler pro Thread mit anschließender sicherer Zusammenführung
*/

#define THREADS 4
#define N 100000

int zähler = 0;


// variante 1
// absichtlich ungeschützter Zugriff
void* workerUngeschützterZugriff(void* arg){
    for (long i = 0; i<N; i++){
        zähler++;
    }
    return NULL;
}


void* ungeschützterZugriff(){


    return NULL;
}

// variante 2
void mutexGeschützterZugriff(){
    pthread_t threads[THREADS];
    for (int i = 0; i<THREADS; i++){
        pthread_create(&threads[i], NULL, workerUngeschützterZugriff, NULL);
    }
    for (int i = 0; i<THREADS; i++){
        pthread_join(threads[i], NULL);
    }

    printf("Ergebnis: %d, erwartet: %d\n", zähler, THREADS * N);
}



// variante 3
void lokalerZähler(){
}



int main(){
    mutexGeschützterZugriff();
    return 0;
}