#include "graphe.h"
#include <stdio.h>
#include <string.h>

/* ============================================================
   graphe.c — implémentation du graphe non orienté pondéré
   ============================================================ */

/* Crée un graphe vide avec une capacité initiale de 8 arêtes */
graphe init_graphe()
{
    return (graphe) {
        .ordre           = 0,
        .aretes          = malloc(8 * sizeof(arete)), // allocation initiale
        .aretes_capacite = 8,
        .nb_aretes       = 0
    };
}

/* Libère la mémoire allouée et remet tous les champs à zéro */
void deinit_graphe(graphe *g)
{
    free(g->aretes);
    g->aretes          = NULL;
    g->nb_aretes       = 0;
    g->ordre           = 0;
    g->aretes_capacite = 0;
}

/* Retourne le nombre de sommets du graphe */
size_t ordre(graphe const *g) { return g->ordre; }

/* Retourne le nombre d'arêtes du graphe */
size_t nb_aretes(graphe const *g) { return g->nb_aretes; }

/* Ajoute un sommet : on incrémente juste le compteur
   car les sommets sont identifiés par leur index (0, 1, 2...) */
void ajouter_sommet(graphe *g) { g->ordre += 1; }

/* Retourne l'index du sommet s, ou UNKNOWN_INDEX s'il n'existe pas */
size_t index_sommet(graphe const *g, sommet s)
{
    return (s < g->ordre) ? s : UNKNOWN_INDEX;
}

/* Retourne une nouvelle arête avec s1 et s2 échangés
   (utilisé pour normaliser : on stocke toujours s1 < s2) */
arete swap_sommets(arete a)
{
    arete res = { .s1 = a.s2, .s2 = a.s1, .poids = a.poids };
    return res;
}

/* Retourne true si l'arête existe dans le graphe.
   (s1,s2) et (s2,s1) sont considérées identiques */
bool existe_arete(graphe const *g, arete a)
{
    if (a.s1 >= g->ordre || a.s2 >= g->ordre)
        return false; // sommets hors limites

    if (a.s1 > a.s2) a = swap_sommets(a); // normalisation

    for (size_t i = 0; i < g->nb_aretes; i++) {
        arete ai = g->aretes[i];
        if (ai.s1 == a.s1 && ai.s2 == a.s2)
            return true;
    }
    return false;
}

/* Retourne le degré du sommet s (= nombre de voisins) */
size_t degre(graphe const *g, sommet s)
{
    sommet sa[1024]; // tableau temporaire pour les voisins
    return sommets_adjacents(g, s, sa);
}

/* Ajoute une arête si :
   - les deux sommets existent et sont distincts
   - l'arête n'existe pas déjà
   Réalloue le tableau (×2) si nécessaire */
bool ajouter_arete(graphe *g, arete a)
{
    if (a.s1 >= g->ordre || a.s2 >= g->ordre) return false; // sommet inexistant
    if (a.s1 == a.s2)                         return false; // boucle interdite
    if (existe_arete(g, a))                   return false; // doublon interdit

    if (g->nb_aretes == g->aretes_capacite) {
        /* tableau plein : on double la capacité */
        g->aretes_capacite *= 2;
        arete *new_aretes = malloc(g->aretes_capacite * sizeof(arete));
        memcpy(new_aretes, g->aretes, g->nb_aretes * sizeof(arete));
        free(g->aretes);
        g->aretes = new_aretes;
    }

    g->aretes[g->nb_aretes] = a;
    g->nb_aretes++;
    return true;
}

/* Retourne l'index de l'arête dans le tableau, ou UNKNOWN_INDEX si absente */
size_t index_arete(graphe const *g, arete a)
{
    for (size_t i = 0; i < g->nb_aretes; i++) {
        arete ai = g->aretes[i];
        /* on accepte les deux sens : (s1,s2) et (s2,s1) */
        if ((ai.s1 == a.s1 && ai.s2 == a.s2) ||
            (ai.s1 == a.s2 && ai.s2 == a.s1))
            return i;
    }
    return UNKNOWN_INDEX;
}

/* Retourne le poids de l'arête, ou 0.0 si elle n'existe pas */
double poids_arete(graphe const *g, arete a)
{
    size_t idx = index_arete(g, a);
    return (idx == UNKNOWN_INDEX) ? 0.0 : g->aretes[idx].poids;
}

/* Modifie le poids d'une arête existante.
   Retourne true si l'arête a été trouvée et modifiée, false sinon */
bool set_poids_arete(graphe *g, arete a, double poids)
{
    size_t idx = index_arete(g, a);
    if (idx == UNKNOWN_INDEX) return false;
    g->aretes[idx].poids = poids;
    return true;
}

/* Remplit le tableau sa[] avec les voisins du sommet s.
   Retourne le nombre de voisins trouvés */
size_t sommets_adjacents(graphe const *g, sommet s, sommet sa[])
{
    size_t nb = 0;
    for (size_t i = 0; i < g->nb_aretes; i++) {
        arete ai = g->aretes[i];
        if (ai.s1 == s) { sa[nb++] = ai.s2; } // s est à gauche → son voisin est à droite
        else if (ai.s2 == s) { sa[nb++] = ai.s1; } // s est à droite → son voisin est à gauche
    }
    return nb;
}

void afficher_chemin(sommet *predecesseur, sommet source, sommet dest)
{
    if (predecesseur[dest] == UNKNOWN_INDEX && dest != source) {
        printf("Aucun chemin de %zu vers %zu\n", source, dest);
        return;
    }

    sommet chemin[256];
    int    longueur = 0;
    sommet courant  = dest;

    /* on remonte de dest vers source en suivant les prédécesseurs */
    while (courant != UNKNOWN_INDEX) {
        chemin[longueur++] = courant;
        courant = predecesseur[courant];
    }

    /* on affiche à l'envers pour avoir source → dest */
    printf("Chemin : ");
    for (int i = longueur - 1; i >= 0; i--) {
        printf("%zu", chemin[i]);
        if (i > 0) printf(" -> ");
    }
    printf("\n");
}