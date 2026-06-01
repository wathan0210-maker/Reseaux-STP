#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "graphe.h"

/*
Faire une structure permettant de lire le fichiers textes de configuration fournis
et de créer automatiquement les equipements avec leur adresse MAC / Ipv4 / liens
*/

// Passer d'un texte en adresse_mac : "AA:BB:CC:DD:EE:FF" -> adresse_mac
adresse_mac parser_mac(const char *chaine) {
    
    adresse_mac mac;
    
    sscanf(chaine, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
           &mac.octets[0], &mac.octets[1], &mac.octets[2],
           &mac.octets[3], &mac.octets[4], &mac.octets[5]);
    
           return mac;
}
 
// Passer d'un texte en adresse Ipv4 : "130.79.80.1" -> adresse_ipv4
adresse_ipv4 parser_ip(const char *chaine) {
    
    adresse_ipv4 ip;
    
    sscanf(chaine, "%hhu.%hhu.%hhu.%hhu",
           &ip.octets[0], &ip.octets[1], &ip.octets[2], &ip.octets[3]);
    
    return ip;
}

// Retourne le nombre d'équipement du réseau écrit dans le fichier de gestion
size_t nb_equipement(const char chemin)
{
    return 0;
}

// Retourne le nombre de liens du réseau écrit dans le fichier de gestion
size_t nb_liens(const char chemin)
{
    return 0;
}

// Lit le fichier et retourne tous les équipements crées en lisant les fichiers
void lire_fichier(const char chemin)
{
    FILE *f = fopen(chemin, "r");
    if (!f) { perror("fopen"); return 0; }
}

