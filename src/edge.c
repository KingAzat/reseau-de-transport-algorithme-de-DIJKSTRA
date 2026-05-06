/* ================================================================
 * edge.c — Gestion des arêtes (liaisons entre stations)
 *
 * Chaque arête est un nœud d'une liste doublement chaînée stockée
 * dans la liste d'adjacence de chaque station.
 * ================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "edge.h"

/* ── Création / destruction ───────────────────────────────────── */

/* Alloue et initialise une nouvelle arête.
   Renvoie NULL si l'allocation échoue. */
Edge *edge_create(int id1, int id2, int duration, const char *color) {
    Edge *e = calloc(1, sizeof(Edge));
    if (!e) return NULL;
    e->id1      = id1;
    e->id2      = id2;
    e->duration = duration;
    /* strncpy garantit qu'on ne dépasse pas le buffer, puis on force '\0' */
    strncpy(e->color, color, MAX_COLOR_LEN - 1);
    e->color[MAX_COLOR_LEN - 1] = '\0';
    e->prev = e->next = NULL;
    return e;
}

/* Libère la mémoire d'une arête (ne modifie pas la liste) */
void edge_destroy(Edge *e) {
    free(e);
}

/* ── Opérations sur la liste doublement chaînée ───────────────── */

/* Ajoute e en queue de la liste [*head, *tail].
   Met à jour *head si la liste était vide. */
void edge_list_append(Edge **head, Edge **tail, Edge *e) {
    e->prev = *tail;
    e->next = NULL;
    if (*tail)
        (*tail)->next = e;  /* Chaîne le dernier élément vers e */
    else
        *head = e;          /* Liste vide : e devient aussi la tête */
    *tail = e;
}

/* Retire e de la liste sans le libérer.
   Relie les voisins entre eux et met à jour *head / *tail si nécessaire. */
void edge_list_remove(Edge **head, Edge **tail, Edge *e) {
    /* Corrige le pointeur «next» du prédécesseur, ou met à jour la tête */
    if (e->prev)
        e->prev->next = e->next;
    else
        *head = e->next;      /* e était la tête */

    /* Corrige le pointeur «prev» du successeur, ou met à jour la queue */
    if (e->next)
        e->next->prev = e->prev;
    else
        *tail = e->prev;      /* e était la queue */

    /* Isole l'élément retiré */
    e->prev = e->next = NULL;
}

/* Libère tous les éléments de la liste et remet *head et *tail à NULL */
void edge_list_destroy(Edge **head, Edge **tail) {
    Edge *cur = *head;
    while (cur) {
        Edge *nxt = cur->next;
        edge_destroy(cur);
        cur = nxt;
    }
    *head = *tail = NULL;
}

/* ── Recherche dans la liste ──────────────────────────────────── */

/* Renvoie la première arête dont les extrémités correspondent
   à (id1, id2) ou (id2, id1) ET dont la couleur correspond.
   Si color == NULL, toute couleur est acceptée. */
Edge *edge_list_find(Edge *head, int id1, int id2, const char *color) {
    for (Edge *e = head; e; e = e->next) {
        /* Le graphe est non orienté : on teste les deux sens */
        int match_ids = (e->id1 == id1 && e->id2 == id2) ||
                        (e->id1 == id2 && e->id2 == id1);
        int match_color = (color == NULL) || (strcmp(e->color, color) == 0);
        if (match_ids && match_color)
            return e;
    }
    return NULL;
}

/* ── Affichage ────────────────────────────────────────────────── */

/* Affiche toutes les arêtes au format «id1 <-> id2  durée=X min  ligne=Y» */
void edge_list_print(Edge *head) {
    if (!head) {
        printf("    (aucune liaison)\n");
        return;
    }
    for (Edge *e = head; e; e = e->next)
        printf("    %d <-> %d  durée=%d min  ligne=%s\n",
               e->id1, e->id2, e->duration, e->color);
}
