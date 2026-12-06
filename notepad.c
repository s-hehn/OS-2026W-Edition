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


// erzeugt die Threads mit dem Worker der gewählten Variante
void threadsTesten(int variante, int anzahlThreads, long anzahlN){
    zähler = 0;
    n = anzahlN;

    pthread_t threads[anzahlThreads];
    for (int i = 0; i<anzahlThreads; i++){
        if (variante == 1){
            pthread_create(&threads[i], NULL, workerUngeschützterZugriff, NULL);
        } else if (variante == 2){
            pthread_create(&threads[i], NULL, workerMutexGeschützt, NULL);
        } else if (variante == 3){
            pthread_create(&threads[i], NULL, workerLokalerZähler, NULL);

    }
    for (int i = 0; i<anzahlThreads; i++){
        pthread_join(threads[i], NULL);
    }

}