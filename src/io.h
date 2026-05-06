#ifndef IO_H
#define IO_H

#include "graph.h"

/* ─── Chargement / sauvegarde de fichiers ─────────────────────── */

/* Charge un réseau depuis un fichier texte .net.
   Renvoie 0 si OK, -1 en cas d'erreur d'ouverture ou de parsing. */
int io_load_net(Graph *g, const char *filename);

/* Sauvegarde le réseau dans un fichier texte .net (lisible).
   Renvoie 0 si OK, -1 en cas d'erreur. */
int io_save_net(const Graph *g, const char *filename);

/* Sauvegarde le réseau dans un fichier binaire .bin (compact).
   Renvoie 0 si OK, -1 en cas d'erreur. */
int io_save_bin(const Graph *g, const char *filename);

/* Charge un réseau depuis un fichier binaire .bin.
   Renvoie 0 si OK, -1 en cas d'erreur. */
int io_load_bin(Graph *g, const char *filename);

/* ─── Menu interactif ──────────────────────────────────────────── */

/* Lance la boucle principale du menu texte interactif.
   Bloque jusqu'à ce que l'utilisateur choisisse «Quitter» (option 0). */
void io_run_menu(Graph *g);

/* ─── Utilitaires de saisie ───────────────────────────────────── */

/* Lit une ligne depuis stdin dans buf (taille size), supprime le '\n'.
   Renvoie buf si OK, NULL en cas d'erreur ou d'EOF. */
char *io_readline(char *buf, int size);

/* Affiche prompt, lit un entier depuis stdin et le stocke dans *out.
   Renvoie 0 si OK, -1 si la saisie est invalide. */
int io_read_int(const char *prompt, int *out);

#endif /* IO_H */
