#ifndef GRAPH_H
#define GRAPH_H

#include "station.h"
#include "edge.h"

/* Nombre maximal d'arêtes supporté (utilisé pour dimensionner certains tableaux) */
#define MAX_EDGES 100000
/* Valeur représentant l'infini (distance non atteinte) = INT_MAX */
#define INF 2147483647

/* ─── Structure du graphe ─────────────────────────────────────── */
typedef struct Graph {
    StationTable *stations;  /* Table de toutes les stations du réseau */
    int           edge_count; /* Nombre total d'arêtes (liaisons logiques) */
} Graph;

/* ─── Résultat de Dijkstra ────────────────────────────────────── */
typedef struct DijkstraResult {
    int  *dist;       /* dist[i]       = durée minimale depuis la source vers la station d'indice i */
    int  *prev_id;    /* prev_id[i]    = id de la station précédente sur le chemin optimal         */
    int  *zones_used; /* zones_used[i] = nombre de zones distinctes traversées jusqu'à i           */
    int   n;          /* Taille des tableaux (= max_id + 1)                                        */
} DijkstraResult;

/* ─── Cycle de vie du graphe ──────────────────────────────────── */

/* Crée un graphe vide — renvoie NULL en cas d'échec d'allocation */
Graph *graph_create(void);

/* Libère toutes les ressources du graphe (stations, arêtes, structure) */
void   graph_destroy(Graph *g);

/* ─── Opérations sur les arêtes ───────────────────────────────── */

/* Ajoute une arête dans LES DEUX SENS (graphe non orienté).
   Renvoie 0 si OK, -1 si l'une des stations n'existe pas. */
int graph_add_edge(Graph *g, int id1, int id2, int duration, const char *color);

/* Supprime l'arête identifiée par (id1, id2, color) dans les deux sens.
   Renvoie 0 si OK, -1 si non trouvée. */
int graph_remove_edge(Graph *g, int id1, int id2, const char *color);

/* Met à jour la durée de l'arête (id1, id2, color) dans les deux sens.
   Renvoie 0 si OK, -1 si non trouvée. */
int graph_update_edge_duration(Graph *g, int id1, int id2,
                               const char *color, int new_duration);

/* ─── Algorithmes ──────────────────────────────────────────────── */

/* Algorithme de Dijkstra depuis la station src_id.
   Critère d'égalité : favorise le chemin traversant le moins de zones.
   L'appelant doit libérer le résultat avec dijkstra_result_free(). */
DijkstraResult *graph_dijkstra(const Graph *g, int src_id);

/* Libère la mémoire allouée par graph_dijkstra() */
void            dijkstra_result_free(DijkstraResult *r);

/* Affiche le chemin optimal de src_id vers dst_id en utilisant
   un résultat de Dijkstra déjà calculé. */
void graph_print_path(const Graph *g, const DijkstraResult *r,
                      int src_id, int dst_id);

/* Centralité de proximité (closeness centrality) :
   renvoie l'id de la station qui minimise la somme des distances vers toutes
   les autres. Renvoie -1 si le graphe est vide ou non connexe. */
int graph_closeness_center(const Graph *g);

/* Parcours en largeur (BFS) limité aux arêtes d'une couleur donnée ;
   affiche les composantes connexes trouvées sur cette ligne. */
void graph_bfs_by_color(const Graph *g, const char *color);

/* ─── Statistiques ─────────────────────────────────────────────── */

/* Affiche un résumé du réseau : nombre de stations, d'arêtes,
   degré moyen et nombre de zones distinctes. */
void graph_print_summary(const Graph *g);

#endif /* GRAPH_H */
