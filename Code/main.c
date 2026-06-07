#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "graphe.h"
#include "lecture_fichier.h"

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage : %s <fichier.cfg>\n", argv[0]);
        return 1;
    }

    graphe g = init_graphe();
    equipement *eq = NULL;

    size_t nb_eq = lire_fichier(argv[1], &eq, &g);
    if (nb_eq == 0)
    {
        fprintf(stderr, "Erreur : fichier vide ou introuvable\n");
        return 1;
    }

    for (size_t i = 0; i < nb_eq; i++)
    {
        afficher_equipement(&eq[i]);
    }

    free(eq);
    return 0;
}