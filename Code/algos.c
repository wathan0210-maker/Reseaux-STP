#include "algos.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <float.h>
#include <string.h>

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

void afficher(graphe const *g)
{
    printf("> ordre = %zu\n", ordre(g));
    printf("> nb_aretes = %zu", nb_aretes(g));
    
    for(size_t i = 0; i < nb_aretes(g); i++)
    {
        
    }
}

void generer_complet(graphe *g, size_t ordre)
{
    for(size_t i = 0; i < ordre; i++)
    {
        ajouter_sommet(g);
    }

    for(size_t i = 0; i < ordre; i++)
    {
        for(size_t j = i + 1; j < ordre; j++)
        {
            arete a = {
                .s1 = i,
                .s2 = j
            };
            if(!existe_arete(g, a))
            {
                ajouter_arete(g, a);
            }
        }
    }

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

uint32_t nb_composantes_connexes(graphe const *g)
{
    bool *tab = malloc(sizeof(bool)* ordre(g));
    int compteur = 0;
    
    for(sommet s = 0; s < ordre(g); s++)
    {
        tab[s] = false;
    }
    
    for(sommet s = 0; s < ordre(g); s++)
    {
        if(!tab[s])
        {
            visite_composante_connexe(g, s, tab);
            compteur++;
        }   
    }
    
    free(tab);
    
    return compteur;    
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

void coloriage_glouton(graphe const *g, uint8_t *couleur_sommet)
{
    for(sommet s = 0; s < ordre(g); s++)
    {
        couleur_sommet[s] = 255;
    }

    uint8_t couleur_max = 0;

    for(sommet s = 0; s < ordre(g); s++)
    {
        sommet sa[64];
        size_t nbsadjacent = sommets_adjacents(g, s, sa);
            
        bool couleur_dispo[couleur_max + 1];

        for(size_t c = 0; c < couleur_max + 1; c++)
        {
            couleur_dispo[c] = true;
        }

        for(size_t i = 0; i < nbsadjacent; i++)
        {
            if(couleur_sommet[sa[i] != 255])
            {
                couleur_dispo[couleur_sommet[sa[i]]] = false;
            }
        }
        
        uint8_t c = 0;
        
        while(c < couleur_max + 1)
        {
            if(couleur_dispo[c])
            {
                break;
            }
            c++;
        }

        if(c == couleur_max + 1)
        {
            couleur_max++;
        }
        couleur_sommet[s] = c;
    }
}

void appliquer_permutation(graphe const *src, graphe *dst, size_t const *permutation)
{
}

uint32_t estimation_nb_chromatique(graphe const *g, uint32_t n)
{
    return 0;
}

void generer_aleatoire(graphe *g, size_t ordre, uint32_t k)
{
    
}

void dijkstra(graphe const *g, sommet s, double const *poids_arete, double *distance_sommet)
{
}

void trier_aretes(arete *aretes_triees, graphe const *g, double const *poids_arete)
{
}

void kruskal(graphe const *g, double const *poids_arete, graphe *acm)
{
}