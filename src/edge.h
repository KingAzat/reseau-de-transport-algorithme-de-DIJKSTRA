#ifndef EDGE_H
#define EDGE_H

/* Longueur maximale du nom de la couleur d'une ligne (ex: "rouge", "bleu"…) */
#define MAX_COLOR_LEN 32

/* ─── Arête (nœud d'une liste doublement chaînée) ─────────────── */
typedef struct Edge {
    int   id1;                  /* Identifiant de la station source      */
    int   id2;                  /* Identifiant de la station destination  */
    int   duration;             /* Durée du trajet en minutes             */
    char  color[MAX_COLOR_LEN]; /* Couleur/nom de la ligne de transport   */
    struct Edge *prev;          /* Maillon précédent dans la liste        */
    struct Edge *next;          /* Maillon suivant dans la liste          */
} Edge;

/* ─── Fonctions utilitaires sur les listes d'arêtes ──────────── */

/* Crée et initialise une arête — renvoie NULL en cas d'échec d'allocation */
Edge *edge_create(int id1, int id2, int duration, const char *color);

/* Libère la mémoire d'une arête */
void  edge_destroy(Edge *e);

/* Ajoute l'arête e en queue de la liste doublement chaînée.
   *head et *tail sont mis à jour. */
void edge_list_append(Edge **head, Edge **tail, Edge *e);

/* Retire l'arête e de la liste (sans la libérer).
   *head et *tail sont mis à jour. */
void edge_list_remove(Edge **head, Edge **tail, Edge *e);

/* Libère toute la liste et remet *head et *tail à NULL */
void edge_list_destroy(Edge **head, Edge **tail);

/* Cherche la première arête correspondant aux deux extrémités ET à la couleur.
   Passer NULL pour color permet de trouver n'importe quelle couleur.
   Le graphe étant non orienté, les deux sens (id1,id2) et (id2,id1) matchent. */
Edge *edge_list_find(Edge *head, int id1, int id2, const char *color);

/* Affiche toutes les arêtes de la liste (format : id1 <-> id2 durée ligne) */
void edge_list_print(Edge *head);

#endif /* EDGE_H */
