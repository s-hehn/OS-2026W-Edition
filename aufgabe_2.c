#include <stdio.h>
#include <stdbool.h>
#include <pthread.h>
#include <stdlib.h>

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

/* Ausgabeformat
[Produzent]   legt ab:  K<kennung>=<wert>   -> ein Element wurde eingefügt
[Konsument n] entnimmt: K<kennung>=<wert>   -> Konsument n hat ein Element entnommen
              Puffer: [ K0=2 | ---- ]       -> Inhalt aller Plätze danach, ---- = leer
                       H/T                  -> H = head (nächste Schreibposition)
                                               T = tail (nächste Leseposition)
*/

#define ANZAHL_ELEMENTE 3
#define LEER -1   // Kennung für einen freien Platz
int gesehen[ANZAHL_ELEMENTE] = {0};
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    int kennung;
    int wert;
} Element;

typedef struct {
    Element *data;
    int kapazitaet;
    int head;   // nächste Schreibposition
    int tail;   // nächste Leseposition
    int count;  // aktuelle Anzahl Elemente
    bool closed;
} RingBuffer;

typedef struct {
    RingBuffer *rb;
    Element *werte;
    int anzahl;
} ProdArgs;

typedef struct {
    RingBuffer *rb;
    int id;
} ConsArgs;

// initialisieren
void rb_init(RingBuffer *rb, int kapazitaet){
    rb->kapazitaet = kapazitaet;
    rb->data = malloc(kapazitaet * sizeof(Element));
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->closed = false;
    for (int i = 0; i < rb->kapazitaet; i++){
        rb->data[i].kennung = LEER;
        rb->data[i].wert = 0;
    }
}

// speicher freigeben
void rb_free(RingBuffer *rb){
    free(rb->data);
}

// Pufferzustand ausgeben (Aufrufer muss lock halten)
void rb_print(RingBuffer *rb){
    // Zeile 1: Inhalt der Plätze
    printf("              Puffer: [");
    for (int i = 0; i < rb->kapazitaet; i++){
        if (rb->data[i].kennung == LEER) {
            printf(" ---- ");
        } else {
            printf(" K%d=%-2d", rb->data[i].kennung, rb->data[i].wert);
        }
        printf(i < rb->kapazitaet-1 ? "|" : "");
    }
    printf("]  (%d/%d belegt)\n", rb->count, rb->kapazitaet);

    // Zeile 2: Markierung von head (H) und tail (T)
    printf("                       ");
    for (int i = 0; i < rb->kapazitaet; i++){
        if (i == rb->head && i == rb->tail) printf("  H/T  ");
        else if (i == rb->head)             printf("   H   ");
        else if (i == rb->tail)             printf("   T   ");
        else                                printf("       ");
    }
    printf("\n");
}

// element hinzufügen
bool rb_push(RingBuffer *rb, Element value){
    pthread_mutex_lock(&lock);
    if (rb->count == rb->kapazitaet){
        pthread_mutex_unlock(&lock);
        return false;
    } else {
         // Element ablegen und Größe anpassen
        rb->data[rb->head] = value;
        rb->count += 1;
        // Head verschieben
        if (rb->head == rb->kapazitaet-1) {
            rb->head = 0;
        } else {
            rb->head += 1;
        }
        printf("[Produzent]   legt ab:  K%d=%d\n", value.kennung, value.wert);
        rb_print(rb);
    }
    pthread_mutex_unlock(&lock);
    return true;
}

// element entfernen
bool rb_pop(RingBuffer *rb, int id){
    pthread_mutex_lock(&lock);
    // überprüfe ob elemente vorhanden und gebe es aus
    if (rb->count == 0){
        pthread_mutex_unlock(&lock);
        return false;
    } else {
        Element e = rb->data[rb->tail];
        // lese und entferne objekt
        rb->data[rb->tail].kennung = LEER;
        rb->data[rb->tail].wert = 0;
        rb->count -= 1;

        // verschiebe tail
        if (rb->tail == rb->kapazitaet-1) {
            rb->tail = 0;
        } else {
            rb->tail += 1;
        }
        // Objekt als gesehen deklarieren

        printf("[Konsument %d] entnimmt: K%d=%d\n", id, e.kennung, e.wert);
        rb_print(rb);

        pthread_mutex_unlock(&lock);
        return true;
    }

}

// puffer schließen
void rb_close(RingBuffer *rb){
    pthread_mutex_lock(&lock);
    rb->closed = true;
    printf("[main]        Puffer geschlossen\n");
    pthread_mutex_unlock(&lock);
}

// geschlossen und leer?
bool rb_finished(RingBuffer *rb){
    pthread_mutex_lock(&lock);
    bool fertig = rb->closed && rb->count == 0;
    pthread_mutex_unlock(&lock);
    return fertig;
}


void *produzent(void *arg){
    ProdArgs *a = arg;
    for (int i = 0; i < a->anzahl; i++){
        while (!rb_push(a->rb, a->werte[i])) {
            // Puffer voll: erneut versuchen
            rb_push(a->rb, a->werte[i]);
        }
    }
    return NULL;
}

void *konsument(void *arg){
    ConsArgs *a = arg;
    while (!rb_finished(a->rb)) {
        rb_pop(a->rb, a->id);
    }
    return NULL;
}

void testlauf(int kapazitaet){
    printf("\n========== Testlauf: Kapazität %d ==========\n", kapazitaet);

    RingBuffer rb;
    rb_init(&rb, kapazitaet);

    // Starte 1 Produzenten, erzeuge je 3 Elemente
    // kennung:wert paar
    Element prod[] = {{0, 2}, {1, 4}, {2, 6}};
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

    rb_free(&rb);
}

int main(void) {
    int kapazitaeten[] = {1, 2, 4};
    for (int i = 0; i < 3; i++){
        testlauf(kapazitaeten[i]);
    }
    return 0;
}