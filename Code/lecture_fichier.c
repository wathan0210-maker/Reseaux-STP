#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "graphe.h"
#include "lecture_fichier.h"

/* ============================================================
   lecture_fichier.c — lecture d'un fichier de configuration réseau
   ============================================================ */

/* Convertit "AA:BB:CC:DD:EE:FF" en struct adresse_mac
   %hhx lit un octet en hexadécimal */
adresse_mac parser_mac(const char *chaine)
{
    adresse_mac mac;
    sscanf(chaine, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
           &mac.octets[0], &mac.octets[1], &mac.octets[2],
           &mac.octets[3], &mac.octets[4], &mac.octets[5]);
    return mac;
}

/* Convertit "192.168.1.1" en struct adresse_ipv4
   %hhu lit un entier non signé sur un octet */
adresse_ipv4 parser_ip(const char *chaine)
{
    adresse_ipv4 ip;
    sscanf(chaine, "%hhu.%hhu.%hhu.%hhu",
           &ip.octets[0], &ip.octets[1],
           &ip.octets[2], &ip.octets[3]);
    return ip;
}

/* Lit la première ligne du fichier qui contient :
   nb_equipements nb_liens
   Consomme aussi le '\n' final pour que fgets() fonctionne ensuite */
void lire_entete(FILE *f, size_t *nb_eq, size_t *nb_liens)
{
    fscanf(f, "%zu %zu", nb_eq, nb_liens);
    int c;
    while ((c = fgetc(f)) != '\n' && c != EOF); // avancer jusqu'à la fin de la ligne
}

/* Lit une ligne d'équipement et crée la structure correspondante.
   Format switch  : 2;MAC;nbPorts;priorite
   Format station : 1;MAC;IP       */
void lire_equipement(const char *ligne, equipement *eq, graphe *g)
{
    int type;
    sscanf(ligne, "%d", &type); // le premier chiffre indique le type

    if (type == 2) { // c'est un switch
        char mac_str[18];
        int  ports, priorite;
        sscanf(ligne, "%*d;%17[^;];%d;%d", mac_str, &ports, &priorite);
        // %*d ignore le type déjà lu, %17[^;] lit la MAC jusqu'au prochain ';'
        *eq = creer_commutateur(parser_mac(mac_str), ports, priorite);

    } else if (type == 1) { // c'est une station
        char mac_str[18], ip_str[16];
        sscanf(ligne, "%*d;%17[^;];%15s", mac_str, ip_str);
        *eq = creer_hote(parser_mac(mac_str), parser_ip(ip_str));
    }

    ajouter_sommet(g); // chaque équipement devient un sommet dans le graphe
}

/* Alloue le tableau d'équipements et lit chaque ligne.
   Retourne 1 si OK, 0 si erreur d'allocation */
int lire_equipements(FILE *f, size_t nb_eq, equipement **eq, graphe *g)
{
    *eq = malloc(nb_eq * sizeof(equipement)); // alloue exactement le bon nombre
    if (!*eq) return 0; // échec malloc

    char ligne[256];
    for (size_t i = 0; i < nb_eq; i++) {
        if (!fgets(ligne, sizeof(ligne), f)) break; // fin de fichier inattendue
        ligne[strcspn(ligne, "\n")] = '\0'; // supprimer le '\n' en fin de ligne
        lire_equipement(ligne, &(*eq)[i], g);
    }
    return 1;
}

/* Lit une ligne de lien et l'ajoute au graphe.
   Format : idx1;idx2;poids */
void lire_lien(const char *ligne, graphe *g)
{
    size_t s1, s2;
    double poids;
    sscanf(ligne, "%zu;%zu;%lf", &s1, &s2, &poids); // %lf lit un double
    arete a = { .s1 = s1, .s2 = s2, .poids = poids };
    ajouter_arete(g, a);
}

/* Lit toutes les lignes de liens */
void lire_liens(FILE *f, size_t nb_liens, graphe *g)
{
    char ligne[256];
    for (size_t i = 0; i < nb_liens; i++) {
        if (!fgets(ligne, sizeof(ligne), f)) break;
        ligne[strcspn(ligne, "\n")] = '\0';
        lire_lien(ligne, g);
    }
}

/* Fonction principale de chargement :
   ouvre le fichier, lit l'en-tête, les équipements, les liens.
   Retourne le nombre d'équipements chargés, 0 en cas d'erreur */
size_t lire_fichier(const char *chemin, equipement **eq, graphe *g)
{
    FILE *f = fopen(chemin, "r");
    if (!f) { perror("fopen"); return 0; } // fichier introuvable

    size_t nb_eq = 0, nb_liens = 0;
    lire_entete(f, &nb_eq, &nb_liens); // lecture de la première ligne

    if (!lire_equipements(f, nb_eq, eq, g)) {
        fclose(f);
        return 0; // erreur d'allocation
    }

    lire_liens(f, nb_liens, g); // lecture des câbles

    fclose(f);
    return nb_eq;
}