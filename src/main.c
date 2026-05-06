/* ================================================================
 * main.c — Point d'entrée du programme réseau de transport
 *
 * Fonctionnement :
 *   1. Création d'un graphe vide.
 *   2. Chargement optionnel d'un fichier .net passé en argument.
 *   3. Lancement du menu interactif.
 *   4. Libération de la mémoire avant de quitter.
 * ================================================================ */

#include <stdio.h>
#include <stdlib.h>

#include "graph.h"   /* Définition du graphe et de ses opérations */
#include "io.h"      /* Chargement de fichiers et menu interactif  */

int main(int argc, char *argv[]) {

    /* Création d'un graphe vide (stations + adjacences) */
    Graph *g = graph_create();
    if (!g) {
        fprintf(stderr, "Erreur : impossible d'allouer le graphe.\n");
        return EXIT_FAILURE;
    }

    /* Chargement optionnel : si un fichier .net est passé en argument */
    if (argc >= 2) {
        printf("Chargement de '%s'...\n", argv[1]);
        if (io_load_net(g, argv[1]) != 0)
            fprintf(stderr, "Avertissement : échec du chargement.\n");
    }

    /* Démarrage du menu interactif — boucle jusqu'à ce que l'utilisateur quitte */
    io_run_menu(g);

    /* Libération de toute la mémoire allouée (graphe, stations, arêtes) */
    graph_destroy(g);
    return EXIT_SUCCESS;
}
