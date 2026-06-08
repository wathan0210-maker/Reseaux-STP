#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "graphe.h"
#include "lecture_fichier.h"

adresse_mac parser_mac(const char *chaine)
{
    adresse_mac mac;
    
    sscanf(chaine, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
           &mac.octets[0], &mac.octets[1], &mac.octets[2],
           &mac.octets[3], &mac.octets[4], &mac.octets[5]);
    
    return mac;
}

adresse_ipv4 parser_ip(const char *chaine)
{
    adresse_ipv4 ip;
    
    sscanf(chaine, "%hhu.%hhu.%hhu.%hhu",
           &ip.octets[0], &ip.octets[1], &ip.octets[2], &ip.octets[3]);
    
    return ip;
}

void lire_entete(FILE *f, size_t *nb_eq, size_t *nb_liens)
{
    fscanf(f, "%zu %zu", nb_eq, nb_liens);
    
    int c;
    
    while ((c = fgetc(f)) != '\n' && c != EOF);
}

void lire_equipement(const char *ligne, equipement *eq, graphe *g)
{
    int type;
    
    sscanf(ligne, "%d", &type);
    
    if (type == 2)
    {
        char mac_str[18];
        int ports, priorite;
        
        sscanf(ligne, "%*d;%17[^;];%d;%d", mac_str, &ports, &priorite);
        
        *eq = creer_commutateur(parser_mac(mac_str), ports, priorite);
    }
    else if (type == 1)
    {
        char mac_str[18], ip_str[16];
        
        sscanf(ligne, "%*d;%17[^;];%15s", mac_str, ip_str);
        
        *eq = creer_hote(parser_mac(mac_str), parser_ip(ip_str));
    }
    
    ajouter_sommet(g);
}

int lire_equipements(FILE *f, size_t nb_eq, equipement **eq, graphe *g)
{
    *eq = malloc(nb_eq * sizeof(equipement));
    
    if (!*eq){return 0;}    
    
    char ligne[256];
    
    for (size_t i = 0; i < nb_eq; i++)
    {
        if (!fgets(ligne, sizeof(ligne), f)){break;}
        
        ligne[strcspn(ligne, "\n")] = '\0';
        
        lire_equipement(ligne, &(*eq)[i], g);
    }
    
    return 1;
}

void lire_lien(const char *ligne, graphe *g)
{
    size_t s1;
    size_t s2;
    
    double poids;
    
    sscanf(ligne, "%zu;%zu;%lf", &s1, &s2, &poids);
    
    arete a = { .s1 = s1, .s2 = s2, .poids = poids };
    
    ajouter_arete(g, a);
}

void lire_liens(FILE *f, size_t nb_liens, graphe *g)
{
    char ligne[256];
    
    for (size_t i = 0; i < nb_liens; i++)
    {
        if (!fgets(ligne, sizeof(ligne), f)){break;}
        
        ligne[strcspn(ligne, "\n")] = '\0';
        
        lire_lien(ligne, g);
    }
}

size_t lire_fichier(const char *chemin, equipement **eq, graphe *g) {
    
    FILE *f = fopen(chemin, "r");
    
    if (!f) {perror("fopen"); return 0;}
    
    size_t nb_eq = 0;
    size_t nb_liens = 0;
    
    lire_entete(f, &nb_eq, &nb_liens);
    
    if (!lire_equipements(f, nb_eq, eq, g))
    {
        fclose(f);
        return 0;
    }
    
    lire_liens(f, nb_liens, g);
    
    fclose(f);
    
    return nb_eq;
}
