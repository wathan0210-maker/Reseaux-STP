#ifndef TYPE_H
#define TYPE_H

#include <stdio.h>
#include <string.h>
/*
faire une structure permettant de stocker les adresses IP et MAC des stations et des switchs
créer des types permettant de représenter des adresses Ethernet et IPV4

Une station sera représentée par les informations suivantes :
— adresse MAC (Ethernet)
— adresse IP
Un switch sera représenté par les informations suivantes :
— adresse MAC (Ethernet)
— nombre de ports
— priorité (pour le protocole STP)
— table de commutation

*/

typedef struct{
    unsigned char octets[6];   // 6 octets attribués pour l'adresse mac car XX:XX:XX:XX:XX:XX
}adresse_mac;

typedef struct{
    unsigned char octets[4]; // 4 octets attribués pour l'adresse ip car X.X.X.X
}adresse_ipv4;

typedef struct{
    adresse_mac mac; 
    adresse_ipv4 ip;
}hote; // un hote c'est une poste type ordi qui possède une adresse mac et ip

#define MAX_ENTREES_TABLE 64 // on défini une constante pour mettre une limite au nombre d'entree
 
typedef struct {
    adresse_mac mac;
    int         port;
    int         valide; /* si retourne 1 = entrée occupée, sinon 0 = vide */
} entree_table; 
/* Dans la table de commutation quand on rentre dedans on enregistre
 son adresse mac, son numéro de port et si l'entree est libre ou non
*/
 
typedef struct {
    entree_table entrees[MAX_ENTREES_TABLE];
    int          nb_entrees;
} table_commutation; 
// Défini le nombre d'entrées max que la table peut avoir


typedef struct{
    adresse_mac mac;
    int nbPorts;
    int priorite;
    //table de commutation a initialisée mais en attendant :
    table_commutation table;
}commutateur; 
/* un Switch qui possede une adresse mac, un nombre de ports, 
un ordre de priorité pour le STP
et une table de commutation pour enregistrer quel port va à quel hote
*/

typedef struct {
    enum { TYPE_HOTE, TYPE_COMMUTATEUR } type;
    union {
        hote     ht;
        commutateur com;
    };
} equipement;
/* un equipement est soit un hote soit un commutateur, 
donc on fait une enum pour les 2 types
*/

#define MAX_EQUIPEMENTS 32 // on défini que le nombre max d'équipements qu'on peut avoir est de 32
 
typedef struct {
    char       nom[64];
    equipement equipements[MAX_EQUIPEMENTS];
    int        nb_equipements;
} reseau_local; 
/* un reseau local comporte un nom de max 64 caracteres, 
un nombre d'equipements
et un tableau d'equipement avec le max d'equipements
*/


/* Création */
equipement creer_hote(adresse_mac mac, adresse_ipv4 ip);
equipement creer_commutateur(adresse_mac mac, int nb_ports, int priorite);
reseau_local creer_reseauLocal(const char *nom);

/* Affichage */
void afficher_mac(adresse_mac mac);
void afficher_ipv4(adresse_ipv4 ip);
void afficher_table(const table_commutation *t);
void afficher_hote(const hote *h);
void afficher_commutateur(const commutateur *c);
void afficher_equipement(const equipement *e);

#endif


