/* ================================================================
 * io.c — Entrées/Sorties : fichiers texte/binaire et menu interactif
 *
 * Ce fichier gère :
 *   - La lecture de lignes et d'entiers depuis stdin
 *   - Le chargement/sauvegarde d'un réseau au format texte (.net)
 *   - Le chargement/sauvegarde d'un réseau au format binaire (.bin)
 *   - Le menu interactif en boucle (options 0 à 15)
 * ================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "io.h"
#include "graph.h"
#include "station.h"
#include "edge.h"

/* ═══════════════════════════════════════════════════════════════
 * UTILITAIRES DE SAISIE
 * ═══════════════════════════════════════════════════════════════ */

/* Lit une ligne depuis stdin, supprime le '\n' final.
   Renvoie buf si OK, NULL en cas d'EOF ou d'erreur. */
char *io_readline(char *buf, int size) {
    if (!fgets(buf, size, stdin)) return NULL;
    buf[strcspn(buf, "\n")] = '\0';  /* Supprime le saut de ligne */
    return buf;
}

/* Affiche prompt, lit un entier en base 10.
   Renvoie 0 si OK et stocke la valeur dans *out, -1 si invalide. */
int io_read_int(const char *prompt, int *out) {
    char buf[64];
    printf("%s", prompt);
    if (!io_readline(buf, sizeof(buf))) return -1;
    char *end;
    long v = strtol(buf, &end, 10);
    /* Saisie invalide si aucun chiffre ou si des caractères traînent */
    if (end == buf || *end != '\0') return -1;
    *out = (int)v;
    return 0;
}

/* ═══════════════════════════════════════════════════════════════
 * FORMAT TEXTE (.net)
 *
 * Structure du fichier :
 *   # Stations
 *   # id nom zone
 *   1 Châtelet 1
 *   ...
 *   # Liaisons
 *   # station1_id station2_id duree couleur
 *   1 2 4 rouge
 *   ...
 * ═══════════════════════════════════════════════════════════════ */

/* Charge un réseau depuis un fichier .net.
   Les lignes commençant par '#' sont des commentaires/en-têtes de section.
   Le nom d'une station peut contenir des espaces → on parse manuellement.
   Renvoie 0 si OK, -1 en cas d'erreur d'ouverture. */
int io_load_net(Graph *g, const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) { perror(filename); return -1; }

    char line[256];
    int section = 0;  /* 0 = aucune, 1 = stations, 2 = liaisons */

    while (fgets(line, sizeof(line), f)) {
        /* Suppression du saut de ligne */
        line[strcspn(line, "\n")] = '\0';

        /* Lignes vides ignorées */
        if (line[0] == '\0') continue;

        /* Commentaires / en-têtes de section */
        if (line[0] == '#') {
            if (strstr(line, "Station"))  section = 1;       /* Section stations  */
            else if (strstr(line, "Liaison")) section = 2;   /* Section liaisons  */
            continue;
        }

        if (section == 1) {
            /* Format attendu : «id nom_avec_espaces zone»
               Stratégie : on parse le premier entier (id), le dernier entier (zone),
               et tout ce qui est entre les deux est le nom. */
            int id, zone;
            char name[MAX_NAME_LEN];
            char *p = line;
            char *end;

            /* Lecture de l'identifiant */
            id = (int)strtol(p, &end, 10);
            if (end == p) continue;   /* Ligne malformée */
            p = end;
            while (*p == ' ') p++;   /* Avance après les espaces */

            /* Dernier jeton = zone, tout ce qui précède = nom */
            char *last_space = strrchr(p, ' ');
            if (!last_space) continue;
            zone = (int)strtol(last_space + 1, NULL, 10);

            /* Copie du nom (entre p et last_space) */
            size_t name_len = (size_t)(last_space - p);
            if (name_len >= MAX_NAME_LEN) name_len = MAX_NAME_LEN - 1;
            strncpy(name, p, name_len);
            name[name_len] = '\0';

            /* Ajout de la station avec l'id issu du fichier (override auto-id) */
            Station *s = station_add(g->stations, name, zone);
            if (s) {
                s->id = id;
                if (id >= g->stations->next_id)
                    g->stations->next_id = id + 1;  /* Maintient la cohérence de l'auto-incrément */
            }

        } else if (section == 2) {
            /* Format attendu : «id1 id2 duree couleur» */
            int id1, id2, dur;
            char color[MAX_COLOR_LEN];
            if (sscanf(line, "%d %d %d %63s", &id1, &id2, &dur, color) != 4)
                continue;   /* Ligne malformée, on l'ignore */
            graph_add_edge(g, id1, id2, dur, color);
        }
    }

    fclose(f);
    return 0;
}

/* Sauvegarde le réseau dans un fichier .net lisible.
   Pour éviter les doublons (graphe non orienté), on n'écrit que
   les arêtes dont id1 <= id2. */
int io_save_net(const Graph *g, const char *filename) {
    FILE *f = fopen(filename, "w");
    if (!f) { perror(filename); return -1; }

    StationTable *t = g->stations;

    /* Section stations */
    fprintf(f, "# Stations\n");
    fprintf(f, "# id nom zone\n");
    for (int i = 0; i < t->size; i++) {
        Station *s = t->data[i];
        fprintf(f, "%d %s %d\n", s->id, s->name, s->zone);
    }

    /* Section liaisons (une seule direction par arête logique) */
    fprintf(f, "# Liaisons\n");
    fprintf(f, "# station1_id station2_id duree couleur\n");
    for (int i = 0; i < t->size; i++) {
        Station *s = t->data[i];
        for (Edge *e = s->adj_head; e; e = e->next) {
            if (e->id1 <= e->id2)   /* Évite d'écrire les deux sens */
                fprintf(f, "%d %d %d %s\n", e->id1, e->id2, e->duration, e->color);
        }
    }

    fclose(f);
    return 0;
}

/* ═══════════════════════════════════════════════════════════════
 * FORMAT BINAIRE (.bin)
 *
 * En-tête : int n_stations, int n_edges
 * Stations : pour chaque → int id, int zone, int name_len, char name[]
 * Arêtes   : pour chaque → int id1, int id2, int duration, int color_len, char color[]
 * ═══════════════════════════════════════════════════════════════ */

/* Sauvegarde le réseau en binaire — compact et rapide à relire */
int io_save_bin(const Graph *g, const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (!f) { perror(filename); return -1; }

    StationTable *t = g->stations;
    int n = t->size;

    /* En-tête */
    fwrite(&n,             sizeof(int), 1, f);
    fwrite(&g->edge_count, sizeof(int), 1, f);

    /* Données de chaque station */
    for (int i = 0; i < n; i++) {
        Station *s = t->data[i];
        fwrite(&s->id,   sizeof(int), 1, f);
        fwrite(&s->zone, sizeof(int), 1, f);
        int nl = (int)strlen(s->name) + 1;   /* Longueur + '\0' */
        fwrite(&nl, sizeof(int), 1, f);
        fwrite(s->name, 1, (size_t)nl, f);
    }

    /* Données des arêtes (une seule direction : id1 <= id2) */
    for (int i = 0; i < n; i++) {
        Station *s = t->data[i];
        for (Edge *e = s->adj_head; e; e = e->next) {
            if (e->id1 <= e->id2) {
                fwrite(&e->id1,      sizeof(int), 1, f);
                fwrite(&e->id2,      sizeof(int), 1, f);
                fwrite(&e->duration, sizeof(int), 1, f);
                int cl = (int)strlen(e->color) + 1;
                fwrite(&cl, sizeof(int), 1, f);
                fwrite(e->color, 1, (size_t)cl, f);
            }
        }
    }

    fclose(f);
    return 0;
}

/* Charge un réseau depuis un fichier binaire .bin.
   Chaque appel fread est vérifié : si le nombre d'éléments lus
   ne correspond pas à l'attendu, le fichier est considéré corrompu. */
int io_load_bin(Graph *g, const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) { perror(filename); return -1; }

    int n, m;  /* Nombre de stations et d'arêtes */
    if (fread(&n, sizeof(int), 1, f) != 1) { fclose(f); return -1; }
    if (fread(&m, sizeof(int), 1, f) != 1) { fclose(f); return -1; }

    /* Lecture des stations */
    for (int i = 0; i < n; i++) {
        int id, zone, nl;
        if (fread(&id,   sizeof(int), 1, f) != 1) { fclose(f); return -1; }
        if (fread(&zone, sizeof(int), 1, f) != 1) { fclose(f); return -1; }
        if (fread(&nl,   sizeof(int), 1, f) != 1) { fclose(f); return -1; }
        /* Sanité sur la longueur du nom pour éviter un buffer overflow */
        if (nl <= 0 || nl > MAX_NAME_LEN) { fclose(f); return -1; }
        char name[MAX_NAME_LEN];
        if ((int)fread(name, 1, (size_t)nl, f) != nl) { fclose(f); return -1; }
        name[nl - 1] = '\0';  /* Garantit la terminaison même si le fichier est altéré */
        Station *s = station_add(g->stations, name, zone);
        if (s) {
            s->id = id;
            if (id >= g->stations->next_id)
                g->stations->next_id = id + 1;
        }
    }

    /* Lecture des arêtes */
    for (int i = 0; i < m; i++) {
        int id1, id2, dur, cl;
        if (fread(&id1, sizeof(int), 1, f) != 1) { fclose(f); return -1; }
        if (fread(&id2, sizeof(int), 1, f) != 1) { fclose(f); return -1; }
        if (fread(&dur, sizeof(int), 1, f) != 1) { fclose(f); return -1; }
        if (fread(&cl,  sizeof(int), 1, f) != 1) { fclose(f); return -1; }
        /* Sanité sur la longueur de la couleur */
        if (cl <= 0 || cl > MAX_COLOR_LEN) { fclose(f); return -1; }
        char color[MAX_COLOR_LEN];
        if ((int)fread(color, 1, (size_t)cl, f) != cl) { fclose(f); return -1; }
        color[cl - 1] = '\0';
        graph_add_edge(g, id1, id2, dur, color);
    }

    fclose(f);
    return 0;
}

/* ═══════════════════════════════════════════════════════════════
 * MENU INTERACTIF
 * ═══════════════════════════════════════════════════════════════ */

/* Affiche le menu principal dans la console */
static void print_menu(void) {
    printf("\n╔══════════════════════════════════════════╗\n");
    printf("║     RÉSEAU DE TRANSPORT INTELLIGENT      ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  CHARGEMENT / SAUVEGARDE                 ║\n");
    printf("║  1. Charger un fichier .net              ║\n");
    printf("║  2. Sauvegarder (texte .net)             ║\n");
    printf("║  3. Sauvegarder (binaire .bin)           ║\n");
    printf("║  4. Charger un fichier .bin              ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  STATIONS                                ║\n");
    printf("║  5. Ajouter une station                  ║\n");
    printf("║  6. Supprimer une station                ║\n");
    printf("║  7. Afficher toutes les stations         ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  LIAISONS                                ║\n");
    printf("║  8. Ajouter une liaison                  ║\n");
    printf("║  9. Supprimer une liaison                ║\n");
    printf("║ 10. Modifier la durée d'une liaison      ║\n");
    printf("║ 11. Afficher liaisons d'une station      ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  ALGORITHMES                             ║\n");
    printf("║ 12. Itinéraire le plus rapide            ║\n");
    printf("║ 13. Station centrale (closeness)         ║\n");
    printf("║ 14. Itinéraire par ligne (BFS couleur)   ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║ 15. Résumé du réseau                     ║\n");
    printf("║  0. Quitter                              ║\n");
    printf("╚══════════════════════════════════════════╝\n");
    printf("Choix : ");
}

/* Boucle principale du menu interactif.
   Lit le choix de l'utilisateur et dispatch vers la bonne action.
   Retourne uniquement quand l'utilisateur choisit 0 (Quitter). */
void io_run_menu(Graph *g) {
    int choice;
    char buf[256];

    while (1) {
        print_menu();
        if (io_read_int("", &choice) != 0) {
            printf("Entrée invalide.\n");
            continue;
        }

        switch (choice) {

        /* ── Chargement / Sauvegarde ──────────────────────────── */

        case 1:
            /* Chargement d'un fichier texte .net */
            printf("Nom du fichier .net : ");
            io_readline(buf, sizeof(buf));
            if (io_load_net(g, buf) == 0)
                printf("Réseau chargé depuis '%s'.\n", buf);
            break;

        case 2:
            /* Sauvegarde au format texte .net */
            printf("Nom du fichier de sortie .net : ");
            io_readline(buf, sizeof(buf));
            if (io_save_net(g, buf) == 0)
                printf("Réseau sauvegardé dans '%s'.\n", buf);
            break;

        case 3:
            /* Sauvegarde au format binaire .bin */
            printf("Nom du fichier de sortie .bin : ");
            io_readline(buf, sizeof(buf));
            if (io_save_bin(g, buf) == 0)
                printf("Réseau sauvegardé (binaire) dans '%s'.\n", buf);
            break;

        case 4:
            /* Chargement d'un fichier binaire .bin */
            printf("Nom du fichier .bin : ");
            io_readline(buf, sizeof(buf));
            if (io_load_bin(g, buf) == 0)
                printf("Réseau chargé (binaire) depuis '%s'.\n", buf);
            break;

        /* ── Stations ─────────────────────────────────────────── */

        case 5: {
            /* Ajout d'une nouvelle station */
            int zone;
            printf("Nom de la station : ");
            io_readline(buf, sizeof(buf));
            if (io_read_int("Zone (1-10) : ", &zone) != 0) break;
            Station *s = station_add(g->stations, buf, zone);
            if (s) printf("Station ajoutée : [%d] %s zone=%d\n", s->id, s->name, s->zone);
            else   printf("Erreur : impossible d'ajouter la station.\n");
            break;
        }

        case 6: {
            /* Suppression d'une station et de toutes ses liaisons.
               On itère uniquement sur les arêtes "directes" (id1 == id) pour
               ne décrémenter edge_count qu'une fois par liaison logique. */
            int id;
            if (io_read_int("ID station à supprimer : ", &id) != 0) break;
            Station *s = station_find_by_id(g->stations, id);
            if (!s) { printf("Station introuvable.\n"); break; }

            for (Edge *e = s->adj_head; e; e = e->next) {
                /* On traite seulement les arêtes canon (station source = id) */
                if (e->id1 != id) continue;

                int nbr = e->id2;
                Station *ns = station_find_by_id(g->stations, nbr);
                if (ns) {
                    /* Retire l'arête inverse de la liste d'adjacence du voisin */
                    Edge *re = edge_list_find(ns->adj_head, nbr, id, e->color);
                    if (re) {
                        edge_list_remove(&ns->adj_head, &ns->adj_tail, re);
                        edge_destroy(re);
                        ns->adj_count--;
                    }
                }
                /* Chaque liaison logique disparaît → on ajuste le compteur */
                g->edge_count--;
            }

            /* station_remove libère les arêtes directes restantes et retire s */
            station_remove(g->stations, id);
            printf("Station %d supprimée.\n", id);
            break;
        }

        case 7:
            /* Affichage de toutes les stations */
            station_print_all(g->stations);
            break;

        /* ── Liaisons ─────────────────────────────────────────── */

        case 8: {
            /* Ajout d'une liaison entre deux stations */
            int id1, id2, dur;
            if (io_read_int("ID station 1 : ", &id1) != 0) break;
            if (io_read_int("ID station 2 : ", &id2) != 0) break;
            if (io_read_int("Durée (min)  : ", &dur)  != 0) break;
            printf("Couleur de ligne : ");
            io_readline(buf, sizeof(buf));
            if (graph_add_edge(g, id1, id2, dur, buf) == 0)
                printf("Liaison ajoutée.\n");
            else
                printf("Erreur : stations introuvables.\n");
            break;
        }

        case 9: {
            /* Suppression d'une liaison par ses deux extrémités et sa couleur */
            int id1, id2;
            if (io_read_int("ID station 1 : ", &id1) != 0) break;
            if (io_read_int("ID station 2 : ", &id2) != 0) break;
            printf("Couleur : ");
            io_readline(buf, sizeof(buf));
            if (graph_remove_edge(g, id1, id2, buf) == 0)
                printf("Liaison supprimée.\n");
            else
                printf("Liaison introuvable.\n");
            break;
        }

        case 10: {
            /* Mise à jour de la durée d'une liaison existante */
            int id1, id2, new_dur;
            if (io_read_int("ID station 1 : ", &id1)    != 0) break;
            if (io_read_int("ID station 2 : ", &id2)    != 0) break;
            printf("Couleur : ");
            io_readline(buf, sizeof(buf));
            if (io_read_int("Nouvelle durée (min) : ", &new_dur) != 0) break;
            if (graph_update_edge_duration(g, id1, id2, buf, new_dur) == 0)
                printf("Durée mise à jour.\n");
            else
                printf("Liaison introuvable.\n");
            break;
        }

        case 11: {
            /* Affichage de toutes les liaisons d'une station donnée */
            int id;
            if (io_read_int("ID station : ", &id) != 0) break;
            Station *s = station_find_by_id(g->stations, id);
            if (!s) { printf("Station introuvable.\n"); break; }
            printf("Liaisons de [%d] %s :\n", s->id, s->name);
            edge_list_print(s->adj_head);
            break;
        }

        /* ── Algorithmes ──────────────────────────────────────── */

        case 12: {
            /* Calcul et affichage du plus court chemin (Dijkstra) */
            int src, dst;
            if (io_read_int("ID station départ  : ", &src) != 0) break;
            if (io_read_int("ID station arrivée : ", &dst) != 0) break;
            DijkstraResult *r = graph_dijkstra(g, src);
            if (!r) { printf("Erreur Dijkstra.\n"); break; }
            graph_print_path(g, r, src, dst);
            dijkstra_result_free(r);
            break;
        }

        case 13: {
            /* Calcul de la station la plus centrale (closeness centrality) */
            printf("Calcul de la station centrale (closeness)...\n");
            int center = graph_closeness_center(g);
            if (center == -1) printf("Graphe vide ou non connexe.\n");
            else {
                Station *s = station_find_by_id(g->stations, center);
                printf("Station centrale : [%d] %s\n", s->id, s->name);
            }
            break;
        }

        case 14: {
            /* BFS par couleur : affiche les composantes connexes d'une ligne */
            printf("Couleur de ligne : ");
            io_readline(buf, sizeof(buf));
            graph_bfs_by_color(g, buf);
            break;
        }

        case 15:
            /* Affichage d'un résumé statistique du réseau */
            printf("Résumé du réseau :\n");
            graph_print_summary(g);
            break;

        case 0:
            /* Sortie propre */
            printf("Au revoir !\n");
            return;

        default:
            printf("Choix invalide.\n");
        }
    }
}
