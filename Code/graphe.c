#include "graphe.h"
#include <stdio.h>
#include <string.h>


graphe init_graphe()
{
    // retourne un graphe
    // dont les champs internes sont initialisés de manière à :
    // - représenter un graphe vide (sans sommet ni arête)
    // - avoir une capacité initiale de 8 pour son tableau d'arêtes

    return (graphe) {
        .ordre = 0,
        .aretes = malloc(8*sizeof(arete)),
        .aretes_capacite = 8,
        .nb_aretes = 0
    };
}

void deinit_graphe(graphe *g)
{
    // libère les ressources (mémoire) qui avaient été allouées
    // pour la graphe donné
    // (utiliser le graphe après cet appel provoque un comportement indéfini)
    free(g -> aretes);
    g -> aretes = 0;
    g -> nb_aretes = 0;
    g -> ordre = 0;
    g -> aretes_capacite = 0;
}

size_t ordre(graphe const *g)
{
    return g -> ordre;
}

size_t nb_aretes(graphe const *g)
{
    return g -> nb_aretes;
}

void ajouter_sommet(graphe *g)
{
    g -> ordre += 1;
}

size_t index_sommet(graphe const *g, sommet s)
{
    // retourne l'index du sommet s dans le graphe g
    // la valeur UNKNOWN_INDEX si le sommet n'existe pas dans g)

    if( s < g->ordre)
    {
        return s;
    }
    return UNKNOWN_INDEX;
}

// une fonction locale "static arete swap_sommets(arete a)" pourra être utile
// cette fonction retourne une nouvelle arête dont les sommets sont les même que l'arête reçue mais inversés

arete swap_sommets(arete a)
{
    arete res;
    res.s1 = a.s2;
    res.s2 = a.s1;
    return res;

    //return (arete){.s1 = a.s2, .s2 = a.s1}
}

bool existe_arete(graphe const *g, arete a)
{
    // retourne true si l'arête a est contenue dans le graphe g, false sinon
    // /!\ l'arête (s1,s2) et l'arête (s2,s1) sont considérées équivalentes
    if (a.s1 >= g->ordre || a.s2 >= g->ordre)
    {
        return false;
    }

    if(a.s1 > a.s2)
    {
        a = swap_sommets(a);
    }
    for(size_t i = 0; i < g->nb_aretes; i++)
    {
        arete ai = g->aretes[i];
        if(ai.s1 == a.s1 && ai.s2 == a.s2)
        {
            return true;
        }
    }
    return false;
}

size_t degre(graphe const *g, sommet s)
{
    sommet sa[1024];
    
    return sommets_adjacents(g, s, sa);
}

bool est_regulier(graphe const *g)
{
    if(ordre(g) <= 1)
    {
        return true;
    }
    
    size_t degres_ref = degre(g, 0);
    
    for(size_t i = 1; i < ordre(g  ); i++)
    {
        if(degre(g, i) != degres_ref)
        {
            return false;
        }
    }
    
    return true;
}

void visite_composante_connexe(graphe const *g, sommet s, bool *visite)
{
    visite[s] = true;

    sommet voisin[64];
    
    size_t nb = sommets_adjacents(g, s, voisin);
    for(size_t i = 0; i < nb; i++)
    {
        if(!visite[voisin[i]])
        {
            visite_composante_connexe(g, s, visite);
        }
    }
    
}

bool sont_connectes(graphe const *g, sommet s1, sommet s2)
{

    bool *visite = malloc(sizeof(bool) * ordre(g));
    
    for(sommet s = 0; s < ordre(g); s++)
    {
        visite[s] = false;
    }
    
    visite_composante_connexe(g, s1, visite);
    
    bool res = visite[s2];
    
    free(visite);
    
    return res;
}


bool ajouter_arete(graphe *g, arete a)
{
    // l'arête a n'est ajoutée que si les conditions suivantes sont remplies :
    //  - les sommets s1 et s2 de a existent dans g
    //  - les sommets s1 et s2 de a sont distincts
    //  - l'arête a n'existe pas dans g

    // /!\ si la capacité actuelle du tableau d'arêtes n'est pas suffisante,
    // /!\ il faut le réallouer.
    // /!\ on peut par exemple doubler la capacité du tableau actuel.

    // retourne true si l'arête a bien été ajoutée, false sinon

    if (a.s1 >= g->ordre || a.s2 >= g->ordre)
    {
        return false;
    }
    if(a.s1 == a.s2)
    {
        return false;
    }
    if(existe_arete(g, a))
    {
        return false;
    }

    if(g->nb_aretes == g->aretes_capacite)
    {
        g->aretes_capacite *=2;
        arete *new_aretes = malloc(g->aretes_capacite * sizeof(arete));
        memcpy(new_aretes, g->aretes, g->nb_aretes * sizeof(arete));
        free(g->aretes);
        g->aretes = new_aretes;
    }
    g->aretes[g->nb_aretes] = a;
    g->nb_aretes++;
    
    return true;
}

size_t index_arete(graphe const *g, arete a)
{
    // retourne l'index de l'arête au sein du tableau d'arêtes de g si l'arête a existe dans g,
    // la valeur UNKNOWN_INDEX sinon

    for(size_t i = 0; i < g -> nb_aretes; i++)
    {
        arete ai = g->aretes[i];

        if((ai.s1 == a.s1 && ai.s2 == a.s2) || (ai.s1 == a.s2 && ai.s2 == a.s1))
        {
            return i; 
        }
    }
    
    return UNKNOWN_INDEX; 
}

// Retourne le poids de l'arête a, ou 0.0 si elle n'existe pas
double poids_arete(graphe const *g, arete a)
{
    size_t idx = index_arete(g, a);

    if (idx == UNKNOWN_INDEX)
    {
        return 0.0;
    }
    
    return g->aretes[idx].poids;
}

// Modifie le poids de l'arête a
// Retourne true si l'arête existe et a été modifiée, false sinon
bool set_poids_arete(graphe *g, arete a, double poids)
{
    size_t idx = index_arete(g, a);
    
    if (idx == UNKNOWN_INDEX)
    {
        return false;
    }

    g->aretes[idx].poids = poids;

    return true;
}

size_t sommets_adjacents(graphe const *g, sommet s, sommet sa[])
{
    // remplit le tableau sa avec les sommets adjacents de s dans g
    // et retourne le nombre de sommets ainsi stockés
    // (on suppose que s fait bien partie du graphe g)
    // (le tableau sa est supposé assez grand pour contenir les sommets adjacents de s)


    size_t nb_adjacents = 0;
    for(size_t i = 0; i < g->nb_aretes; i++)
    {
        arete ai = g->aretes[i];
        if(ai.s1 ==s)
        {
            sa[nb_adjacents] = ai.s2;
            nb_adjacents++;
        }
        else if(ai.s2 == s)
        {
            sa[nb_adjacents] = ai.s1;
            nb_adjacents++;
        }
    }

    return nb_adjacents;
}

void dijkstra(graphe const *g, sommet source, double const *poids_arete, double *distance_sommet)
{
    size_t n = ordre(g);

    // Tableau des sommets déjà traités (visités)
    bool *visite = calloc(n, sizeof(bool));

    // Initialisation : toutes les distances à l'infini, sauf la source à 0
    for (size_t i = 0; i < n; i++)
    {
        distance_sommet[i] = 1.0 / 0.0; // +infini
    }
    distance_sommet[source] = 0.0;

    for (size_t etape = 0; etape < n; etape++)
    {
        // 1. Trouver le sommet non visité avec la plus petite distance connue
        sommet u = UNKNOWN_INDEX;

        for (size_t i = 0; i < n; i++)
        {
            if (!visite[i] && (u == UNKNOWN_INDEX || distance_sommet[i] < distance_sommet[u]))
            {
                u = i;
            }
        }

        // Si tous les sommets restants sont inaccessibles, on arrête
        if (u == UNKNOWN_INDEX || distance_sommet[u] == 1.0 / 0.0)
        {    
            break;
        }

        visite[u] = true;

        // 2. Relâcher les voisins de u
        sommet voisins[n];
        size_t nb_voisins = sommets_adjacents(g, u, voisins);

        for (size_t i = 0; i < nb_voisins; i++)
        {
            sommet v = voisins[i];
            
            if (visite[v])
            {
                continue;
            }

            // Récupère le poids du lien u-v via son index dans le tableau d'arêtes
            size_t idx = index_arete(g, (arete){.s1 = u, .s2 = v});
            double poids = poids_arete[idx];

            double nouvelle_dist = distance_sommet[u] + poids;
            
            if (nouvelle_dist < distance_sommet[v])
            {
                distance_sommet[v] = nouvelle_dist;
            }
        }
    }

    free(visite);
}

void afficher_chemin(sommet *predecesseur, sommet source, sommet dest)
{
    if (predecesseur[dest] == UNKNOWN_INDEX && dest != source)
    {
        printf("Aucun chemin de %zu vers %zu\n", source, dest);
        return;
    }

    // On remonte les prédécesseurs de dest jusqu'à src
    // et on stocke le chemin à l'envers dans un tableau
    sommet chemin[256];
    int longueur = 0;

    sommet courant = dest;

    while (courant != UNKNOWN_INDEX)
    {
        chemin[longueur++] = courant;
        courant = predecesseur[courant];
    }

    // On affiche à l'envers pour avoir src → dest
    printf("Chemin : ");
    for (int i = longueur - 1; i >= 0; i--)
    {
        printf("%zu", chemin[i]);
        if (i > 0)
        {
            printf(" → ");
        }
    }

    printf("\n");
}