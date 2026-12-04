#include <stdio.h>
#include <stdbool.h>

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

#include <stdio.h>
#include <stdbool.h>

#define RB_SIZE 4

typedef struct {
    int data[RB_SIZE];
    int head;   // nächste Schreibposition
    int tail;   // nächste Leseposition
    int count;  // aktuelle Anzahl Elemente
} RingBuffer;

// initialisieren
void rb_init(RingBuffer *rb){
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
}

// element hinzufügen
void* rb_push(RingBuffer *rb, int value){
    if (rb->count == RB_SIZE){
        printf("Speicher voll");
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
    return 0;
}

// element entfernen
void* rb_pop(RingBuffer *rb){
    // überprüfe ob elemente vorhanden und gebe es aus
    if (rb->count == 0){
        printf("Speicher ist leer");
        return 0;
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
        return 0;
    }

}

void* rb_read(RingBuffer rb){
    printf("head=%d, tail=%d, count=%d\n", rb.head, rb.tail, rb.count);
    for (int i = 0; i < RB_SIZE; i++){
        printf("%d\n", rb.data[i]);
    }
    return 0;

}

int main(void) {
    RingBuffer rb;
    rb_init(&rb);
    for (int i=1; i<5; i++){
        rb_push(&rb, i);
        rb_read(rb);

    }
    rb_pop(&rb);
    rb_read(rb);
    rb_pop(&rb);
    rb_read(rb);
    rb_push(&rb, 5);
    rb_read(rb);

    return 0;
}