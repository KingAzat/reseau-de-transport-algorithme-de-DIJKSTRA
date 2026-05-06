# 📤 Guide de `io.c` : Communiquer avec l'Ordinateur

Dans ce fichier, on apprend à l'ordinateur à **lire** ce que tu écris au clavier et à **enregistrer** ton réseau dans des fichiers pour ne pas perdre ton travail.

---

## 🛠️ 1. Lire ce que l'utilisateur écrit
*Lignes 27 à 45*

Quand tu tapes sur ton clavier, l'ordinateur reçoit une longue suite de lettres. Ces fonctions permettent de ranger ces lettres proprement.

```c
char *io_readline(char *buf, int size) {
    if (!fgets(buf, size, stdin)) return NULL;
    buf[strcspn(buf, "\n")] = '\0';  /* On enlève le "Entrée" à la fin */
    return buf;
}
```
👉 **Explication :** Imagine que tu écris un message sur une feuille. `fgets` lit le message. Mais comme tu as appuyé sur la touche "Entrée", il y a un petit symbole invisible à la fin. `strcspn` sert à gommer ce symbole pour que le texte soit tout propre.

---

## 📄 2. Sauvegarder et Charger ton Réseau

Il y a deux manières de sauvegarder :
1.  **Le format Texte (.net)** : C'est comme un carnet de notes que tu peux ouvrir et lire toi-même.
2.  **Le format Binaire (.bin)** : C'est un code secret que seul l'ordinateur comprend. C'est beaucoup plus rapide et ça prend moins de place.

### A. Le format Texte (.net)
*Lignes 65 à 132*

```c
if (line[0] == '#') {
    if (strstr(line, "Station"))  section = 1;
    else if (strstr(line, "Liaison")) section = 2;
    continue;
}
```
👉 **Explication :** L'ordinateur lit le fichier ligne par ligne. Si la ligne commence par un `#`, c'est une étiquette qui dit : "Attention, après ça, ce sont des stations !" ou "Après ça, ce sont des rails !".

---

### B. Le format Binaire (.bin)
*Lignes 175 à 213*

```c
fwrite(&n,             sizeof(int), 1, f);
fwrite(&g->edge_count, sizeof(int), 1, f);
```
👉 **Explication :** `fwrite` (File Write), c'est comme si l'ordinateur prenait une photo directe de sa mémoire et la posait dans le fichier. C'est très rapide car il n'a pas besoin de traduire les nombres en lettres.

---

## 🎮 3. Le Menu Interactif : Le Centre de Contrôle
*Lignes 304 à 510*

La fonction **`io_run_menu`** est le cerveau qui attend tes ordres. C'est une boucle géante (`while(1)`) qui ne s'arrête que si tu choisis `0` pour quitter.

```c
switch (choice) {
    case 1: // Charger un fichier
        /* ... code ... */
        break;
    case 5: // Ajouter une station
        /* ... code ... */
        break;
    case 12: // Itinéraire le plus rapide
        /* ... code ... */
        break;
}
```
👉 **Explication :** Le `switch` est comme un grand standard téléphonique. Selon le numéro que tu tapes (choix), il te branche sur le bon service (ajouter une station, calculer un chemin, etc.).

---

## 🛠️ 4. Petit défi pour toi !

Le menu affiche des jolies bordures (lignes 270-297). Tu peux essayer de changer les symboles `═` ou `║` par autre chose, comme des étoiles `*` ou des coeurs `♥`, pour personnaliser ton menu !

---
**Maintenant, tu sais comment faire parler ton programme et comment il se souvient de tout !** 💾✨
