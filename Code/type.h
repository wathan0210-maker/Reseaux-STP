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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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




equipement creer_hote(adresse_mac mac, adresse_ipv4 ip) {
    equipement eq;
    eq.type   = TYPE_HOTE;
    eq.ht.mac = mac;
    eq.ht.ip  = ip;
    return eq;
} 
/* creer un hote en definissant que :
il est un equipement de type hote
a une adresse mac et ip
*/

equipement creer_commutateur(adresse_mac mac, int nb_ports, int priorite) {
    equipement eq;
    eq.type         = TYPE_COMMUTATEUR;
    eq.com.mac      = mac;
    eq.com.nbPorts  = nb_ports;
    eq.com.priorite = priorite;
    eq.com.table.nb_entrees    = 0;
    for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
        eq.com.table.entrees[i].valide = 0;
    } /* toutes les entrées sont initialisées comme vides */
    return eq;  
}
/* creer un commutateur en definissant que :
il est un equipement de type commutateur
a une adresse mac
a un nombre de ports
a un ordre de priorité pour le STP
a une table de commutation initialisées à 0 :
il n'y a pas encore d'hote enregistré
-> on initialise les entrées à 0 = vide/libre
*/

reseau_local creer_reseauLocal(const char *nom){
    reseau_local rl;


}









// AFFICHAGEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEE

void afficher_mac(adresse_mac mac) {
    for (int i = 0; i < 6; i++) {
        printf("%02X", mac.octets[i]);
        if (i < 5) printf(":");
    }
}
 
void afficher_ipv4(adresse_ipv4 ip) {
    printf("%d.%d.%d.%d",
           ip.octets[0], ip.octets[1],
           ip.octets[2], ip.octets[3]);
}
 
void afficher_table(const table_commutation *t) {
    printf("  +--------------------------+--------+\n");
    printf("  | Adresse MAC              |  Port  |\n");
    printf("  +--------------------------+--------+\n");
    if (t->nb_entrees == 0) {
        printf("  | (table vide)             |        |\n");
    } else {
        for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
            if (t->entrees[i].valide) {
                printf("  | ");
                afficher_mac(t->entrees[i].mac);
                printf(" |  %4d  |\n", t->entrees[i].port);
            }
        }
    }
    printf("  +--------------------------+--------+\n");
}
 
void afficher_hote(const hote *h) {
    printf("  [STATION]\n");
    printf("  MAC : ");
    afficher_mac(h->mac);
    printf("\n  IP  : ");
    afficher_ipv4(h->ip);
    printf("\n");
}
 
void afficher_commutateur(const commutateur *c) {
    printf("  [COMMUTATEUR]\n");
    printf("  MAC      : ");
    afficher_mac(c->mac);
    printf("\n  Ports    : %d", c->nbPorts);
    printf("\n  Priorité : %d\n", c->priorite);
    printf("  Table de commutation (%d entrée(s)) :\n", c->table.nb_entrees);
    afficher_table(&c->table);
}
 
void afficher_equipement(const equipement *e) {
    switch (e->type) {
        case TYPE_HOTE:
            afficher_hote(&e->ht);
            break;
        case TYPE_COMMUTATEUR:
            afficher_commutateur(&e->com);
            break;
        default:
            printf("  [Type inconnu]\n");
    }
}



