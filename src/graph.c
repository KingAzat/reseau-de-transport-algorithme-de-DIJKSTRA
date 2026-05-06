/* ================================================================
 * graph.c — Implémentation du graphe de réseau de transport
 *
 * Ce fichier contient :
 *   - Un tas binaire min (priority queue) pour l'algorithme de Dijkstra
 *   - La création/destruction du graphe
 *   - L'ajout, la suppression et la mise à jour d'arêtes
 *   - L'algorithme de Dijkstra avec critère de tie-break (zones)
 *   - La reconstruction et l'affichage du chemin optimal
 *   - La centralité de proximité (closeness centrality)
 *   - Le parcours en largeur par couleur de ligne (BFS)
 *   - Les statistiques du réseau
 * ================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "graph.h"

/* ═══════════════════════════════════════════════════════════════
 * TAS BINAIRE MIN (file de priorité) pour Dijkstra
 *
 * Clé primaire   : durée (dist)
 * Clé secondaire : nombre de zones traversées (tie-break)
 * ═══════════════════════════════════════════════════════════════ */

/* Nœud du tas : associe une station à sa distance courante */
typedef struct HeapNode {
    int station_id;  /* Identifiant de la station */
    int dist;        /* Distance/durée courante    */
    int zones;       /* Nombre de zones traversées */
} HeapNode;

/* Tas binaire min avec tableau de positions pour decrease-key en O(log n) */
typedef struct Heap {
    HeapNode *data;   /* Tableau des nœuds du tas                          */
    int       size;   /* Nombre d'éléments actuellement dans le tas        */
    int       capacity; /* Capacité allouée du tableau                     */
    int      *pos;    /* pos[station_id] = indice dans data[], -1 si absent */
    int       max_id; /* Taille du tableau pos                             */
} Heap;

/* Comparaison : -1 si a < b (a prioritaire), +1 si a > b */
static int heap_cmp(const HeapNode *a, const HeapNode *b) {
    if (a->dist != b->dist) return a->dist - b->dist;      /* Priorité : durée   */
    return a->zones - b->zones;                             /* Tie-break : zones  */
}

/* Échange les nœuds aux indices i et j et met à jour pos[] */
static void heap_swap(Heap *h, int i, int j) {
    HeapNode tmp = h->data[i];
    h->data[i]   = h->data[j];
    h->data[j]   = tmp;
    h->pos[h->data[i].station_id] = i;
    h->pos[h->data[j].station_id] = j;
}

/* Remonte le nœud en position i vers la racine tant qu'il est plus petit */
static void heap_sift_up(Heap *h, int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (heap_cmp(&h->data[i], &h->data[parent]) < 0) {
            heap_swap(h, i, parent);
            i = parent;
        } else break;
    }
}

/* Descend le nœud en position i vers les feuilles tant qu'il est plus grand */
static void heap_sift_down(Heap *h, int i) {
    while (1) {
        int left  = 2 * i + 1;
        int right = 2 * i + 2;
        int small = i;
        if (left  < h->size && heap_cmp(&h->data[left],  &h->data[small]) < 0) small = left;
        if (right < h->size && heap_cmp(&h->data[right], &h->data[small]) < 0) small = right;
        if (small == i) break;
        heap_swap(h, i, small);
        i = small;
    }
}

/* Crée un tas vide pour max_id stations et une capacité initiale */
static Heap *heap_create(int capacity, int max_id) {
    Heap *h   = malloc(sizeof(Heap));
    h->data   = malloc((size_t)capacity * sizeof(HeapNode));
    h->pos    = malloc((size_t)(max_id + 1) * sizeof(int));
    h->size   = 0;
    h->capacity = capacity;
    h->max_id   = max_id;
    /* Initialise toutes les positions à -1 (absent du tas) */
    for (int i = 0; i <= max_id; i++) h->pos[i] = -1;
    return h;
}

/* Libère la mémoire du tas */
static void heap_destroy(Heap *h) {
    free(h->data);
    free(h->pos);
    free(h);
}

/* Insère un nouveau nœud (station_id, dist, zones) dans le tas.
   Agrandit le tableau si nécessaire puis remonte le nœud. */
static void heap_push(Heap *h, int station_id, int dist, int zones) {
    /* Doublement de capacité si le tas est plein */
    if (h->size >= h->capacity) {
        h->capacity *= 2;
        h->data = realloc(h->data, (size_t)h->capacity * sizeof(HeapNode));
    }
    int i = h->size++;
    h->data[i].station_id = station_id;
    h->data[i].dist       = dist;
    h->data[i].zones      = zones;
    h->pos[station_id]    = i;
    heap_sift_up(h, i);
}

/* Extrait et renvoie le nœud minimum (racine du tas).
   Remplace la racine par le dernier élément puis redescend. */
static HeapNode heap_pop(Heap *h) {
    HeapNode top = h->data[0];
    h->pos[top.station_id] = -1;  /* Marque la station comme absente */
    h->size--;
    if (h->size > 0) {
        h->data[0] = h->data[h->size];
        h->pos[h->data[0].station_id] = 0;
        heap_sift_down(h, 0);
    }
    return top;
}

/* Diminue la clé d'un nœud déjà présent dans le tas et le remonte.
   Utilisé quand on trouve un chemin plus court vers station_id. */
static void heap_decrease_key(Heap *h, int station_id, int new_dist, int new_zones) {
    int i = h->pos[station_id];
    h->data[i].dist  = new_dist;
    h->data[i].zones = new_zones;
    heap_sift_up(h, i);
}

/* ═══════════════════════════════════════════════════════════════
 * GRAPHE — Création / destruction
 * ═══════════════════════════════════════════════════════════════ */

/* Crée un graphe vide avec une table de 64 stations initiales.
   Renvoie NULL en cas d'échec d'allocation. */
Graph *graph_create(void) {
    Graph *g = calloc(1, sizeof(Graph));
    if (!g) return NULL;
    g->stations = station_table_create(64);
    if (!g->stations) { free(g); return NULL; }
    g->edge_count = 0;
    return g;
}

/* Libère le graphe, ses stations et toutes leurs arêtes */
void graph_destroy(Graph *g) {
    if (!g) return;
    station_table_destroy(g->stations);
    free(g);
}

/* ─── Opérations sur les arêtes ───────────────────────────────── */

/* Ajoute une liaison bidirectionnelle entre id1 et id2.
   Crée une arête dans la liste de s1 ET une arête inverse dans la liste de s2.
   Renvoie 0 si OK, -1 si l'une des stations n'existe pas. */
int graph_add_edge(Graph *g, int id1, int id2, int duration, const char *color) {
    Station *s1 = station_find_by_id(g->stations, id1);
    Station *s2 = station_find_by_id(g->stations, id2);
    if (!s1 || !s2) return -1;

    /* Arête directe dans la liste d'adjacence de s1 */
    Edge *e1 = edge_create(id1, id2, duration, color);
    if (!e1) return -1;
    edge_list_append(&s1->adj_head, &s1->adj_tail, e1);
    s1->adj_count++;

    /* Arête inverse dans la liste d'adjacence de s2 (sauf boucle id1==id2) */
    if (id1 != id2) {
        Edge *e2 = edge_create(id2, id1, duration, color);
        if (!e2) return -1;
        edge_list_append(&s2->adj_head, &s2->adj_tail, e2);
        s2->adj_count++;
    }

    g->edge_count++;  /* On compte une liaison logique (non les deux demi-arêtes) */
    return 0;
}

/* Supprime la liaison (id1, id2, color) dans les deux sens.
   Renvoie 0 si OK, -1 si l'arête n'existe pas. */
int graph_remove_edge(Graph *g, int id1, int id2, const char *color) {
    Station *s1 = station_find_by_id(g->stations, id1);
    Station *s2 = station_find_by_id(g->stations, id2);
    if (!s1 || !s2) return -1;

    /* Suppression du côté s1 */
    Edge *e1 = edge_list_find(s1->adj_head, id1, id2, color);
    if (!e1) return -1;
    edge_list_remove(&s1->adj_head, &s1->adj_tail, e1);
    edge_destroy(e1);
    s1->adj_count--;

    /* Suppression du côté s2 (si ce n'est pas une boucle) */
    if (id1 != id2) {
        Edge *e2 = edge_list_find(s2->adj_head, id2, id1, color);
        if (e2) {
            edge_list_remove(&s2->adj_head, &s2->adj_tail, e2);
            edge_destroy(e2);
            s2->adj_count--;
        }
    }

    g->edge_count--;
    return 0;
}

/* Met à jour la durée d'une liaison dans les deux sens.
   Renvoie 0 si OK, -1 si l'arête n'est pas trouvée des deux côtés. */
int graph_update_edge_duration(Graph *g, int id1, int id2,
                               const char *color, int new_duration) {
    Station *s1 = station_find_by_id(g->stations, id1);
    Station *s2 = station_find_by_id(g->stations, id2);
    if (!s1 || !s2) return -1;

    Edge *e1 = edge_list_find(s1->adj_head, id1, id2, color);
    Edge *e2 = edge_list_find(s2->adj_head, id2, id1, color);
    if (!e1 || !e2) return -1;

    /* Mise à jour dans les deux listes d'adjacence */
    e1->duration = new_duration;
    e2->duration = new_duration;
    return 0;
}

/* ═══════════════════════════════════════════════════════════════
 * ALGORITHME DE DIJKSTRA
 *
 * À chaque étape, on extrait la station de distance minimale,
 * puis on relaxe toutes ses arêtes sortantes.
 * Tie-break : en cas d'égalité de durée, on préfère le chemin
 * traversant le moins de zones tarifaires distinctes.
 * ═══════════════════════════════════════════════════════════════ */

DijkstraResult *graph_dijkstra(const Graph *g, int src_id) {
    StationTable *t = g->stations;
    if (!t || t->size == 0) return NULL;

    /* Calcul du plus grand identifiant pour dimensionner les tableaux */
    int max_id = 0;
    for (int i = 0; i < t->size; i++)
        if (t->data[i]->id > max_id) max_id = t->data[i]->id;

    /* Allocation du résultat */
    DijkstraResult *r = malloc(sizeof(DijkstraResult));
    r->n        = max_id + 1;
    r->dist     = malloc((size_t)r->n * sizeof(int));
    r->prev_id  = malloc((size_t)r->n * sizeof(int));
    r->zones_used = malloc((size_t)r->n * sizeof(int));

    /* Initialisation : toutes distances à l'infini, prédécesseur inconnu */
    for (int i = 0; i < r->n; i++) {
        r->dist[i]      = INT_MAX;
        r->prev_id[i]   = -1;
        r->zones_used[i] = 0;
    }

    Station *src = station_find_by_id(t, src_id);
    if (!src) { dijkstra_result_free(r); return NULL; }

    /* La source est à distance 0 et occupe 1 zone (la sienne) */
    r->dist[src_id]       = 0;
    r->zones_used[src_id] = 1;

    /* Insertion de la source dans le tas */
    Heap *heap = heap_create(t->size, max_id);
    heap_push(heap, src_id, 0, 1);

    while (heap->size > 0) {
        HeapNode cur = heap_pop(heap);
        int u_id   = cur.station_id;
        int u_dist = cur.dist;

        /* Entrée périmée : on a déjà trouvé un meilleur chemin */
        if (u_dist > r->dist[u_id]) continue;

        Station *u = station_find_by_id(t, u_id);
        if (!u) continue;

        /* Relaxation de chaque arête sortante de u */
        for (Edge *e = u->adj_head; e; e = e->next) {
            int v_id = (e->id1 == u_id) ? e->id2 : e->id1;
            int new_dist = r->dist[u_id] + e->duration;

            Station *v = station_find_by_id(t, v_id);
            if (!v) continue;

            /* Calcul du nombre de zones distinctes sur le nouveau chemin.
               On remonte le chemin depuis u jusqu'à la source pour savoir
               si la zone de v est déjà connue (acceptable ≤ 10000 nœuds). */
            int v_zone_known = 0;
            int tmp_id = u_id;
            while (tmp_id != -1 && tmp_id != src_id) {
                Station *tmp = station_find_by_id(t, tmp_id);
                if (tmp && tmp->zone == v->zone) { v_zone_known = 1; break; }
                tmp_id = r->prev_id[tmp_id];
            }
            /* Vérifie aussi la zone de la source */
            if (!v_zone_known && src->zone == v->zone) v_zone_known = 1;

            int new_zones = r->zones_used[u_id] + (v_zone_known ? 0 : 1);

            /* On met à jour si le nouveau chemin est meilleur (durée ou zones) */
            int better = (new_dist < r->dist[v_id]) ||
                         (new_dist == r->dist[v_id] && new_zones < r->zones_used[v_id]);

            if (better) {
                r->dist[v_id]      = new_dist;
                r->prev_id[v_id]   = u_id;
                r->zones_used[v_id] = new_zones;

                /* Mise à jour dans le tas (decrease-key ou insertion initiale) */
                if (heap->pos[v_id] >= 0)
                    heap_decrease_key(heap, v_id, new_dist, new_zones);
                else
                    heap_push(heap, v_id, new_dist, new_zones);
            }
        }
    }

    heap_destroy(heap);
    return r;
}

/* Libère les tableaux et la structure d'un résultat Dijkstra */
void dijkstra_result_free(DijkstraResult *r) {
    if (!r) return;
    free(r->dist);
    free(r->prev_id);
    free(r->zones_used);
    free(r);
}

/* ─────────────────────────────────────────────────────────────── */

/* Affiche le chemin optimal de src_id à dst_id à partir d'un résultat Dijkstra.
   Reconstruit le chemin en remontant le tableau prev_id (de dst vers src),
   le stocke dans un tableau, puis l'affiche en sens inverse. */
void graph_print_path(const Graph *g, const DijkstraResult *r,
                      int src_id, int dst_id) {
    /* Destination inaccessible depuis la source */
    if (r->dist[dst_id] == INT_MAX) {
        printf("  Aucun chemin de %d à %d.\n", src_id, dst_id);
        return;
    }

    /* Reconstruction du chemin dans un tableau (de dst vers src) */
    int path[MAX_STATIONS];
    int len = 0;
    int cur = dst_id;
    while (cur != -1) {
        path[len++] = cur;
        if (cur == src_id) break;
        cur = r->prev_id[cur];
    }

    /* Affichage du chemin (de src vers dst) avec les lignes empruntées */
    printf("  Itinéraire (%d min, %d zone(s)) :\n",
           r->dist[dst_id], r->zones_used[dst_id]);
    for (int i = len - 1; i >= 0; i--) {
        Station *s = station_find_by_id(g->stations, path[i]);
        if (!s) continue;   /* Garde : ne devrait pas arriver sur un graphe sain */
        printf("    → [%d] %s (zone %d)", s->id, s->name, s->zone);
        if (i > 0) {
            /* Trouve la ligne (couleur) qui relie cette station à la suivante */
            Station *next = station_find_by_id(g->stations, path[i - 1]);
            if (next) {
                Edge *e = edge_list_find(s->adj_head, s->id, next->id, NULL);
                if (e) printf("  — ligne %s (%d min)", e->color, e->duration);
            }
        }
        printf("\n");
    }
}

/* ─────────────────────────────────────────────────────────────── */

/* Centralité de proximité :
   Pour chaque station, calcule la somme des distances vers toutes les autres
   grâce à Dijkstra. Renvoie l'id de la station avec la plus petite somme
   (parmi celles qui atteignent toutes les autres).
   Renvoie -1 si le graphe est vide ou totalement non connexe. */
int graph_closeness_center(const Graph *g) {
    StationTable *t = g->stations;
    if (!t || t->size == 0) return -1;

    int  best_id  = -1;
    long best_sum = LONG_MAX;

    for (int i = 0; i < t->size; i++) {
        int src_id = t->data[i]->id;
        DijkstraResult *r = graph_dijkstra(g, src_id);
        if (!r) continue;

        /* Somme des distances vers toutes les autres stations */
        long sum = 0;
        int  reachable = 0;
        for (int j = 0; j < t->size; j++) {
            int vid = t->data[j]->id;
            if (vid < r->n && r->dist[vid] != INT_MAX) {
                sum += r->dist[vid];
                reachable++;
            }
        }
        dijkstra_result_free(r);

        /* On ne retient la station que si elle atteint TOUTES les autres */
        if (reachable == t->size && sum < best_sum) {
            best_sum = sum;
            best_id  = src_id;
        }
    }
    return best_id;
}

/* ─────────────────────────────────────────────────────────────── */

/* Parcours en largeur (BFS) limité aux arêtes de la couleur donnée.
   Identifie et affiche les composantes connexes sur cette ligne de transport.
   Ignore les stations n'ayant aucune arête de cette couleur. */
void graph_bfs_by_color(const Graph *g, const char *color) {
    StationTable *t = g->stations;
    if (!t || t->size == 0) return;

    /* Tableau de marquage : visited[i] = 1 si la station d'indice i a été vue */
    int *visited = calloc((size_t)(t->size), sizeof(int));
    if (!visited) return;

    int component = 0;  /* Numéro de la composante courante */

    for (int i = 0; i < t->size; i++) {
        if (visited[i]) continue;

        Station *start = t->data[i];

        /* Vérifie si cette station a au moins une arête de la couleur demandée */
        int has_color = 0;
        for (Edge *e = start->adj_head; e; e = e->next)
            if (strcmp(e->color, color) == 0) { has_color = 1; break; }
        if (!has_color) { visited[i] = 1; continue; }  /* Station hors de cette ligne */

        /* Lancement du BFS pour cette composante */
        component++;
        printf("  Composante %d (ligne %s) :", component, color);

        int queue[MAX_STATIONS];
        int head = 0, tail = 0;
        queue[tail++] = i;
        visited[i] = 1;

        while (head < tail) {
            int ci = queue[head++];
            Station *cs = t->data[ci];
            printf(" %s", cs->name);

            /* Exploration des voisins reliés par une arête de la même couleur */
            for (Edge *e = cs->adj_head; e; e = e->next) {
                if (strcmp(e->color, color) != 0) continue;
                int nbr_id = (e->id1 == cs->id) ? e->id2 : e->id1;
                /* Recherche de l'indice du voisin dans la table */
                for (int k = 0; k < t->size; k++) {
                    if (!visited[k] && t->data[k]->id == nbr_id) {
                        visited[k] = 1;
                        queue[tail++] = k;
                    }
                }
            }
        }
        printf("\n");
    }

    if (component == 0)
        printf("  Aucune station sur la ligne '%s'.\n", color);

    free(visited);
}

/* ─────────────────────────────────────────────────────────────── */

/* Affiche un résumé statistique du réseau :
   - Nombre de stations
   - Nombre de liaisons logiques
   - Degré moyen (= 2 × nb_liaisons / nb_stations)
   - Nombre de zones tarifaires distinctes (entre 1 et 10) */
void graph_print_summary(const Graph *g) {
    StationTable *t = g->stations;
    if (!t) return;

    int n = t->size;
    int m = g->edge_count;

    /* Comptage des zones distinctes (indices 1 à 10) */
    int zones[11] = {0};
    int zone_count = 0;
    for (int i = 0; i < n; i++) {
        int z = t->data[i]->zone;
        if (z >= 1 && z <= 10 && !zones[z]) { zones[z] = 1; zone_count++; }
    }

    printf("  Stations  : %d\n", n);
    printf("  Liaisons  : %d\n", m);
    printf("  Degré moy : %.2f\n", n > 0 ? (2.0 * m / n) : 0.0);
    printf("  Zones     : %d\n", zone_count);
}
