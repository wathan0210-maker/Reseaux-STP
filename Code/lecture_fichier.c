#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "graphe.h"

// "AA:BB:CC:DD:EE:FF" -> adresse_mac
adresse_mac parser_mac(const char *chaine) {
    adresse_mac mac;
    sscanf(chaine, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
           &mac.octets[0], &mac.octets[1], &mac.octets[2],
           &mac.octets[3], &mac.octets[4], &mac.octets[5]);
    return mac;
}

// "130.79.80.1" -> adresse_ipv4
adresse_ipv4 parser_ip(const char *chaine) {
    adresse_ipv4 ip;
    sscanf(chaine, "%hhu.%hhu.%hhu.%hhu",
           &ip.octets[0], &ip.octets[1], &ip.octets[2], &ip.octets[3]);
    return ip;
}

// Lit la première ligne du fichier déjà ouvert : "nb_eq nb_liens"
void lire_entete(FILE *f, size_t *nb_eq, size_t *nb_liens) {
    fscanf(f, "%zu %zu", nb_eq, nb_liens);
    int c;
    while ((c = fgetc(f)) != '\n' && c != EOF);
}

// Lit UNE ligne d'équipement déjà nettoyée (sans \n) et remplit eq[i].
// Ajoute aussi le sommet correspondant dans le graphe.
// Format station       : 1;MAC;IP
// Format commutateur   : 2;MAC;nb_ports;priorité
void lire_equipement(const char *ligne, equipement *eq, graphe *g) {
    
    int type;
    sscanf(ligne, "%d", &type);

    if (type == 2) {
        char mac_str[18];
        int ports, priorite;
        sscanf(ligne, "%*d;%17[^;];%d;%d", mac_str, &ports, &priorite);
        *eq = creer_commutateur(parser_mac(mac_str), ports, priorite);

    } else if (type == 1) {
        char mac_str[18], ip_str[16];
        sscanf(ligne, "%*d;%17[^;];%15s", mac_str, ip_str);
        *eq = creer_hote(parser_mac(mac_str), parser_ip(ip_str));
    }

    ajouter_sommet(g);
}

// Lit toutes les lignes de liens (nb_liens lignes) depuis f et les ajoute au graphe.
void lire_liens(FILE *f, size_t nb_liens, graphe *g) {
    char ligne[256];
    for (size_t i = 0; i < nb_liens; i++) {
        if (!fgets(ligne, sizeof(ligne), f)) break;
        ligne[strcspn(ligne, "\n")] = '\0';
        lire_lien(ligne, g);
    }
}

// Ouvre le fichier, orchestre les trois phases de lecture,
// retourne le nombre d'équipements lus (0 en cas d'erreur).
size_t lire_fichier(const char *chemin, equipement **eq, graphe *g) {
    FILE *f = fopen(chemin, "r");
    if (!f) { perror("fopen"); return 0; }

    size_t nb_eq = 0, nb_liens = 0;
    lire_entete(f, &nb_eq, &nb_liens);

    if (!lire_equipements(f, nb_eq, eq, g)) {
        fclose(f);
        return 0;
    }

    lire_liens(f, nb_liens, g);

    fclose(f);
    return nb_eq;
}