# 🗺️ Guide Ultra-Clair de `graph.c` : Ton Réseau de Transport

Ce guide explique chaque bloc important de ton code. On va regarder le code et comprendre ce qu'il fait, ligne par ligne.

---

## 🛠️ 1. Les Outils du Débutant (Lexique)

Avant de commencer, rappelle-toi :
*   **`struct`** : Une boîte avec des tiroirs (chaque tiroir contient une info).
*   **`*` (Pointeur)** : Imagine que tu as un coffre aux trésors, mais il est trop lourd pour le porter. Au lieu de ça, tu as une petite carte qui dit : "Le coffre est à 10 pas du grand chêne". Le pointeur, c'est cette carte. Ça permet de manipuler de gros objets sans avoir à les déplacer !
*   **`&` (Adresse)** : C'est quand tu demandes à l'ordinateur : "Hé, quel est le chemin pour aller à ce coffre ?".
*   **`->`** : C'est comme dire "Prends la carte, va au coffre, et ouvre le tiroir du haut".

---

## 🚀 2. Analyse du Code Bloc par Bloc

### A. Le Tas (Heap) : La File d'Attente Intelligente
*Lignes 30 à 43*

Le "Tas" sert à ranger les stations pour toujours trouver la plus proche en premier.

```c
typedef struct HeapNode {
    int station_id;  /* Numéro de la station */
    int dist;        /* Temps pour y aller (le plus court possible) */
    int zones;       /* Nombre de zones traversées */
} HeapNode;
```
👉 **Explication :** C'est une petite fiche qui note l'identité de la station et à quel point elle est loin.

```c
typedef struct Heap {
    HeapNode *data;     /* Tableau des fiches */
    int       size;     /* Combien de fiches on a */
    int       capacity; /* Combien on peut en mettre au max */
    int      *pos;      /* Où est rangée chaque station dans le tableau */
} Heap;
```
👉 **Explication :** C'est le classeur qui contient toutes les fiches.

---

### B. Créer le Terrain de Jeu (Le Graphe)
*Lignes 150 à 157*

```c
Graph *graph_create(void) {
    Graph *g = calloc(1, sizeof(Graph));
    if (!g) return NULL;
    g->stations = station_table_create(64);
    /* ... */
    return g;
}
```
👉 **Explication :** 
1. `Graph *g = calloc(...)` : On achète un nouveau plateau de jeu vide.
2. `g->stations = ...` : On prépare un grand tableau pour lister toutes les stations (on commence avec 64 places).

---

### C. Tracer les Rails (Ajouter une Arête)
*Lignes 171 à 192*

C'est ici qu'on relie deux stations entre elles.

```c
int graph_add_edge(Graph *g, int id1, int id2, int duration, const char *color) {
    Station *s1 = station_find_by_id(g->stations, id1);
    Station *s2 = station_find_by_id(g->stations, id2);
    /* ... */
    Edge *e1 = edge_create(id1, id2, duration, color);
    edge_list_append(&s1->adj_head, &s1->adj_tail, e1);
    /* ... */
}
```
👉 **Explication :** 
1. On cherche la station 1 et la station 2.
2. On crée un "Edge" (un rail).
3. `edge_list_append` : On accroche ce rail à la liste de la station 1. C'est comme coller une étiquette sur la station 1 qui dit "Maintenant, tu peux aller à la station 2 !".

---

### D. Dijkstra : Le Chercheur de Chemin Magique
*Lignes 249 à 337*

C'est le robot qui trouve le trajet le plus rapide. 

```c
while (heap->size > 0) {
    HeapNode cur = heap_pop(heap); // On prend la station la plus proche
    
    for (Edge *e = u->adj_head; e; e = e->next) { // On regarde tous ses voisins
        int new_dist = r->dist[u_id] + e->duration; // On calcule le nouveau temps
        
        if (new_dist < r->dist[v_id]) { // Si c'est plus rapide qu'avant...
            r->dist[v_id] = new_dist;   // On met à jour le record !
            r->prev_id[v_id] = u_id;    // On note par où on est passé.
        }
    }
}
```
👉 **Explication :** 
1. Le robot sort la station la plus proche de son sac (`heap_pop`).
2. Il explore tous les rails qui partent de cette station.
3. Si il voit qu'un chemin est plus rapide que celui qu'il connaissait déjà, il efface l'ancien record et écrit le nouveau !
4. Il note aussi `prev_id` (le prédécesseur) pour se souvenir du chemin du retour.

---

### E. Résumé du Réseau
*Lignes 499 à 518*

```c
void graph_print_summary(const Graph *g) {
    /* ... */
    printf("  Stations  : %d\n", n);
    printf("  Liaisons  : %d\n", m);
    printf("  Zones     : %d\n", zone_count);
}
```
👉 **Explication :** C'est le tableau de bord. Il compte simplement combien de stations et de traits il y a sur ton dessin.

---

## 🛠️ 3. Comment Modifier le Code (À Ton Tour !)

Tu veux devenir un pro ? Essaie ça :

1.  **Changer les Couleurs** : Dans `graph_add_edge`, essaie de forcer toutes les lignes à être "Rouge" pour voir ce qui se passe.
2.  **Doubler les Temps** : Dans Dijkstra, au moment de calculer `new_dist`, ajoute `+ 100` à chaque fois. Les trajets seront tous très longs dans tes calculs !
3.  **Ajouter un Message** : Trouve `printf` dans le code et change le texte entre les guillemets `" "`. C'est comme ça qu'on fait parler l'ordinateur.

---

## 💡 Le Secret des Pointer `*`
Si tu vois `Graph *g`, imagine que `g` est une télécommande. Tu n'as pas le téléviseur (le Graphe) dans ta main, mais tu as la télécommande pour le contrôler de loin. Si tu casses la télécommande, tu ne peux plus toucher au téléviseur !
