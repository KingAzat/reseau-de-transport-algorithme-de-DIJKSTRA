# 🛤️ Guide de `edge.c` : Les Rails et les Chaînes

Dans ce fichier, on gère les **arêtes** (les rails). Mais attention, on ne les range pas n'importe comment ! On utilise une **liste doublement chaînée**.

---

## 🔗 1. C'est quoi une Liste Doublement Chaînée ?

Imagine une chenille où chaque anneau est une arête (un rail).
- Chaque anneau a une main gauche qui tient l'anneau d'avant (`prev`).
- Chaque anneau a une main droite qui tient l'anneau d'après (`next`).
Grâce à ça, on peut parcourir la ligne de train dans les deux sens très facilement !

---

## 🛠️ 2. Analyse du Code Bloc par Bloc

### A. La Structure de l'Arête
*Lignes 8 à 15 (dans edge.h)*

```c
typedef struct Edge {
    int   id1;        /* Station de départ */
    int   id2;        /* Station d'arrivée */
    int   duration;   /* Temps en minutes */
    char  color[32];  /* Nom de la ligne (ex: "Ligne 1") */
    struct Edge *prev; /* La main gauche (vers l'avant) */
    struct Edge *next; /* La main droite (vers l'après) */
} Edge;
```
👉 **Explication :** C'est la fiche technique d'un rail. Elle contient toutes les infos et les deux "mains" (`prev` et `next`) pour s'accrocher aux autres rails.

---

### B. Créer un nouveau Rail
*Lignes 18 à 29*

```c
Edge *edge_create(int id1, int id2, int duration, const char *color) {
    Edge *e = calloc(1, sizeof(Edge));
    if (!e) return NULL;
    e->id1 = id1;
    e->id2 = id2;
    /* ... on copie la couleur ... */
    e->prev = e->next = NULL;
    return e;
}
```
👉 **Explication :** 
1. `calloc` : On fabrique un nouveau rail tout neuf à l'usine.
2. On note dessus d'où il part et où il va.
3. Au début, ses mains sont vides (`NULL`), il n'est accroché à rien.

---

### C. Accrocher un Rail (Append)
*Lignes 40 à 48*

```c
void edge_list_append(Edge **head, Edge **tail, Edge *e) {
    e->prev = *tail; // Le nouveau rail attrape la main du dernier
    e->next = NULL;
    if (*tail)
        (*tail)->next = e; // Le dernier attrape la main du nouveau
    else
        *head = e; // Si c'est le tout premier, il devient le chef (head)
    *tail = e; // Le nouveau devient le dernier (tail)
}
```
👉 **Explication :** C'est comme ajouter un wagon à la fin d'un train. Le nouveau wagon donne la main au dernier, et le dernier lui donne la main en retour.

---

### D. Décrocher un Rail (Remove)
*Lignes 52 à 67*

C'est l'étape la plus délicate ! Si on enlève un rail au milieu, il faut que ses voisins se donnent la main pour que la chaîne ne soit pas coupée.

```c
if (e->prev)
    e->prev->next = e->next; // Le voisin d'avant attrape le voisin d'après
else
    *head = e->next; // Si on enlève le premier, le deuxième devient le chef

if (e->next)
    e->next->prev = e->prev; // Le voisin d'après attrape le voisin d'avant
```
👉 **Explication :** C'est comme si tu enlevais un ami d'une ronde. Les deux amis qui étaient à ses côtés doivent maintenant se tenir la main pour refermer le cercle.

---

### E. Trouver un Rail spécifique
*Lignes 85 à 95*

```c
for (Edge *e = head; e; e = e->next) {
    int match_ids = (e->id1 == id1 && e->id2 == id2) ||
                    (e->id1 == id2 && e->id2 == id1);
    /* ... */
}
```
👉 **Explication :** On parcourt la chaîne de rail en rail. Comme un rail fonctionne dans les deux sens, on vérifie si `id1` et `id2` correspondent, peu importe l'ordre !

---

## 🛠️ 3. Idée de modification

Dans la fonction **`edge_list_print`** (ligne 106), tu peux changer le look des rails !
Au lieu de `printf(" %d <-> %d ")`, tu peux essayer de dessiner un petit train :
`printf(" %d 🚂🚃🚃 %d ")`. 

---
**Bravo ! Tu maîtrises maintenant les chaînes magiques qui relient tes stations !** ⛓️✨
