/* ================================================================
 * station.c — Gestion de la table de stations (tableau dynamique)
 *
 * La table est un tableau de pointeurs vers Station, qui grandit
 * automatiquement par doublement de capacité.
 * Chaque station possède une liste d'adjacence doublement chaînée
 * contenant ses arêtes (liaisons vers d'autres stations).
 * ================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "station.h"
#include "edge.h"

/* ── Création / destruction de la table ───────────────────────── */

/* Alloue une table avec initial_capacity emplacements.
   Renvoie NULL en cas d'échec d'allocation. */
StationTable *station_table_create(int initial_capacity) {
    StationTable *t = malloc(sizeof(StationTable));
    if (!t) return NULL;

    /* Tableau de pointeurs initialisés à NULL grâce à calloc */
    t->data = calloc((size_t)initial_capacity, sizeof(Station *));
    if (!t->data) { free(t); return NULL; }

    t->size     = 0;
    t->capacity = initial_capacity;
    t->next_id  = 1;  /* Les IDs commencent à 1 */
    return t;
}

/* Libère toutes les arêtes de chaque station, puis les stations,
   puis le tableau et la structure elle-même. */
void station_table_destroy(StationTable *t) {
    if (!t) return;
    for (int i = 0; i < t->size; i++) {
        if (t->data[i]) {
            /* Libère la liste d'adjacence avant de libérer la station */
            edge_list_destroy(&t->data[i]->adj_head, &t->data[i]->adj_tail);
            free(t->data[i]);
        }
    }
    free(t->data);
    free(t);
}

/* ── Ajout d'une station ──────────────────────────────────────── */

/* Ajoute une station avec le nom et la zone fournis.
   Agrandit le tableau si nécessaire (doublement de capacité).
   Renvoie un pointeur vers la nouvelle station, ou NULL si erreur. */
Station *station_add(StationTable *t, const char *name, int zone) {
    if (!t || !name) return NULL;

    /* Doublement de capacité si le tableau est plein */
    if (t->size >= t->capacity) {
        int new_cap = t->capacity * 2;
        Station **tmp = realloc(t->data, (size_t)new_cap * sizeof(Station *));
        if (!tmp) return NULL;
        t->data     = tmp;
        t->capacity = new_cap;
    }

    /* Allocation et initialisation de la station */
    Station *s = calloc(1, sizeof(Station));
    if (!s) return NULL;

    s->id   = t->next_id++;  /* Attribution de l'identifiant unique */
    s->zone = zone;
    strncpy(s->name, name, MAX_NAME_LEN - 1);
    s->name[MAX_NAME_LEN - 1] = '\0';  /* Garantit la terminaison de la chaîne */
    s->adj_head  = NULL;
    s->adj_tail  = NULL;
    s->adj_count = 0;

    t->data[t->size++] = s;
    return s;
}

/* ── Recherche ────────────────────────────────────────────────── */

/* Parcourt le tableau et renvoie la station dont l'id correspond.
   Renvoie NULL si aucune station ne correspond. */
Station *station_find_by_id(const StationTable *t, int id) {
    if (!t) return NULL;
    for (int i = 0; i < t->size; i++)
        if (t->data[i] && t->data[i]->id == id)
            return t->data[i];
    return NULL;
}

/* Parcourt le tableau et renvoie la station dont le nom correspond (strcmp exact).
   Renvoie NULL si aucune station ne correspond. */
Station *station_find_by_name(const StationTable *t, const char *name) {
    if (!t || !name) return NULL;
    for (int i = 0; i < t->size; i++)
        if (t->data[i] && strcmp(t->data[i]->name, name) == 0)
            return t->data[i];
    return NULL;
}

/* ── Suppression ──────────────────────────────────────────────── */

/* Supprime la station identifiée par id :
   libère ses arêtes, la station elle-même, puis décale le tableau
   pour le maintenir compact. Renvoie 0 si OK, -1 si introuvable. */
int station_remove(StationTable *t, int id) {
    if (!t) return -1;
    for (int i = 0; i < t->size; i++) {
        if (t->data[i] && t->data[i]->id == id) {
            /* Libération des arêtes de la liste d'adjacence */
            edge_list_destroy(&t->data[i]->adj_head, &t->data[i]->adj_tail);
            free(t->data[i]);

            /* Décalage vers la gauche pour combler le trou */
            for (int j = i; j < t->size - 1; j++)
                t->data[j] = t->data[j + 1];
            t->data[--t->size] = NULL;  /* Efface le dernier emplacement */
            return 0;
        }
    }
    return -1;  /* Station non trouvée */
}

/* ── Affichage ────────────────────────────────────────────────── */

/* Affiche une station sur une ligne : [id] nom  zone=Z  liaisons=N */
void station_print(const Station *s) {
    if (!s) return;
    printf("  [%d] %-30s  zone=%d  liaisons=%d\n",
           s->id, s->name, s->zone, s->adj_count);
}

/* Affiche toutes les stations au format tableau avec en-tête */
void station_print_all(const StationTable *t) {
    if (!t || t->size == 0) {
        printf("  (aucune station)\n");
        return;
    }
    /* En-tête du tableau */
    printf("  %-5s  %-30s  %-5s  %s\n", "ID", "Nom", "Zone", "Liaisons");
    printf("  %s\n", "-------------------------------------------------------");
    for (int i = 0; i < t->size; i++)
        station_print(t->data[i]);
}
