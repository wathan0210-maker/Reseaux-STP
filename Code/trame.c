#include "trame.h"
#include <stdio.h>

trame_ethernet creer_trame(adresse_mac src, adresse_mac dest){

    trame_ethernet t;

    t.source  = src;
    t.destination = dest;

    return t;

}


void afficher_trame_utilisateur(const trame_ethernet *t){

    printf("Source      : ");
    afficher_mac(t->source);
    printf("\n");
 
    printf("Destination : ");
    afficher_mac(t->destination);
    printf("\n");

}


void afficher_trame_brut(const trame_ethernet *t){

    // on a donc 12 octets, 6 destination + 6 source
    unsigned char trame[12];

    for (size_t i = 0; i < 6; i++)
        trame[i] = t.destination.octets[i];

    for (size_t i = 0; i < 6; i++) 
        trame[6 + i] = t.source.octets[i];

     printf("affichage brut (12 octets) :\n");
    printf("Offset   : ");
    for (size_t i = 0; i < 12; i++) printf("%02X ", i);
    printf("\n");
    printf("Contenu  : ");
    for (size_t i = 0; i < 12; i++) printf("%02X ", trame[i]);
    printf("\n");
    printf("[-- destination --]  [---- source ----]\n");

}

