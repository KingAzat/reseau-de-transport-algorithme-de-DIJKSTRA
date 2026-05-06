#ifndef STATION_H
#define STATION_H

#include <stddef.h>

/* Longueur maximale du nom d'une station (inclut le '\0' terminal) */
#define MAX_NAME_LEN 64
/* Nombre maximal de stations dans le réseau */
#define MAX_STATIONS 10000

/* Déclaration anticipée pour éviter les inclusions circulaires */
typedef struct Edge Edge;

/* ─── Station ─────────────────────────────────────────────────── */
typedef struct Station {
    int    id;              /* Identifiant unique auto-incrémenté          */
    char   name[MAX_NAME_LEN]; /* Nom de la station                        */
    int    zone;            /* Zone tarifaire (1 à 10)                     */
    Edge  *adj_head;        /* Tête de la liste d'adjacence (arêtes)       */
    Edge  *adj_tail;        /* Queue de la liste d'adjacence               */
    int    adj_count;       /* Nombre d'arêtes dans la liste d'adjacence   */
} Station;

/* ─── Table de stations (tableau dynamique) ───────────────────── */
typedef struct StationTable {
    Station **data;    /* Tableau de pointeurs vers les stations    */
    int       size;    /* Nombre de stations actuellement stockées  */
    int       capacity;/* Capacité allouée du tableau               */
    int       next_id; /* Prochain identifiant à attribuer (auto++) */
} StationTable;

/* Crée une table de stations avec la capacité initiale donnée.
   Renvoie NULL en cas d'échec d'allocation. */
StationTable *station_table_create(int initial_capacity);

/* Libère toutes les stations et la table elle-même */
void          station_table_destroy(StationTable *t);

/* Ajoute une nouvelle station — renvoie un pointeur vers elle, ou NULL */
Station *station_add(StationTable *t, const char *name, int zone);

/* Recherche par identifiant — renvoie NULL si introuvable */
Station *station_find_by_id(const StationTable *t, int id);

/* Recherche par nom exact — renvoie NULL si introuvable */
Station *station_find_by_name(const StationTable *t, const char *name);

/* Supprime une station de la table — renvoie 0 si OK, -1 si introuvable */
int station_remove(StationTable *t, int id);

/* Affiche une seule station (id, nom, zone, degré) */
void station_print(const Station *s);

/* Affiche toutes les stations au format tableau */
void station_print_all(const StationTable *t);

#endif /* STATION_H */
