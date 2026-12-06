#include <stdio.h>
#include <stdbool.h>
#include <pthread.h>

/* FIFO-Puffer
FIFO-Puffer mit konfigurierbarer Kapazität für mehrere Produzenten und Konsumenten.
Mit Mutex und Bedinungsvariablen
Bei vollem Puffer warten Produzenten, bei leerem Puffer warten Konsumenten

Wenn alle Produzenten beendet sind, wird der Puffer geshlossen
Verbleibende Elemente werden noch entnommen, anschließend müssen alle Konsumenten terminieren
Festlegung, wie sich ein Einfügeversuch nach dem Schließen verhält

Eindeutige Elementkennungen
Prüfen, dass jedes erzeugte Element genau einmal entnommen wurde
Testen Sie Kapazität eins und unterschiedliche Kombis von Produzenten und Konsumenten
*/

#define RB_SIZE 4
#define ANZAHL_ELEMENTE 3
int gesehen[ANZAHL_ELEMENTE] = {0};
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    int data[RB_SIZE];
    int head;   // nächste Schreibposition
    int tail;   // nächste Leseposition
    int count;  // aktuelle Anzahl Elemente
    bool closed;
} RingBuffer;

typedef struct {
    RingBuffer *rb;
    int *werte;
    int anzahl;
} ProdArgs;

typedef struct {
    RingBuffer *rb;
    int id;
} ConsArgs;

typedef struct {
    int kennung;
    int wert;
} Element;

// initialisieren
void rb_init(RingBuffer *rb){
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->closed = false;
    for (int i = 0; i < RB_SIZE; i++){
        rb->data[i] = 0;
    }
}

// element hinzufügen
bool rb_push(RingBuffer *rb, int value){
    pthread_mutex_lock(&lock);
    if (rb->count == RB_SIZE){
        pthread_mutex_unlock(&lock);
        return false;
    } else {
         // Element ablegen und Größe anpassen
        rb->data[rb->head] = value;
        rb->count += 1;
        // Head verschieben
        if (rb->head == RB_SIZE-1) {
            rb->head = 0;
        } else {
            rb->head += 1;
        }
    }
    pthread_mutex_unlock(&lock);
    return true;
}

// element entfernen
bool rb_pop(RingBuffer *rb){
    pthread_mutex_lock(&lock);
    // überprüfe ob elemente vorhanden und gebe es aus
    if (rb->count == 0){
        pthread_mutex_unlock(&lock);
        return false;
    } else {
        printf("Gelesen: %d\n", rb->data[rb->tail]);
        // lese und entferne objekt
        rb->data[rb->tail] = 0;
        rb->count -= 1;

        // verschiebe tail
        if (rb->tail == RB_SIZE-1) {
            rb->tail = 0;
        } else {
            rb->tail += 1;
        }
        // Objekt als gesehen deklarieren

        pthread_mutex_unlock(&lock);
        return true;
    }

}

// puffer schließen
void rb_close(RingBuffer *rb){
    pthread_mutex_lock(&lock);
    rb->closed = true;
    pthread_mutex_unlock(&lock);
}

// geschlossen und leer?
bool rb_finished(RingBuffer *rb){
    pthread_mutex_lock(&lock);
    bool fertig = rb->closed && rb->count == 0;
    pthread_mutex_unlock(&lock);
    return fertig;
}

void rb_read(RingBuffer *rb){
    pthread_mutex_lock(&lock);
    printf("head=%d, tail=%d, count=%d\n", rb->head, rb->tail, rb->count);
    for (int i = 0; i < RB_SIZE; i++){
        printf("%d\n", rb->data[i]);
    }
    pthread_mutex_unlock(&lock);
}


void *produzent(void *arg){
    ProdArgs *a = arg;
    for (int i = 0; i < a->anzahl; i++){
        while (!rb_push(a->rb, a->werte[i])) {
            // Puffer voll: erneut versuchen
            rb_push(a->rb, a->werte[i]);
        }
        rb_read(a->rb);
    }
    return NULL;
}

void *konsument(void *arg){
    ConsArgs *a = arg;
    while (!rb_finished(a->rb)) {
        rb_pop(a->rb);
    }
    return NULL;
}

int main(void) {
    RingBuffer rb;
    rb_init(&rb);

    // Starte 1 Produzenten, erzeuge je 3 Elemente
    // kennung:wert paar
    int prod[] = {{0, 2}, {1, 4}, {2, 6}};
    ProdArgs args = { &rb, prod, 3 };
    pthread_t threadProd;
    pthread_create(&threadProd, NULL, produzent, &args);

    // Starte 1 Konsument
    ConsArgs cargs = { &rb, 0 };
    pthread_t threadKons;
    pthread_create(&threadKons, NULL, konsument, &cargs);

    pthread_join(threadProd, NULL);
    rb_close(&rb);
    pthread_join(threadKons, NULL);

    return 0;
}