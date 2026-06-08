#include "type.h"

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

reseau_local creer_reseauLocal(const char *nom)
{
    reseau_local rl;
    
    strncpy(rl.nom, nom, sizeof(rl.nom)-1);
    
    rl.nom[sizeof(rl.nom)-1] = '\0';

    rl.nb_equipements = 0;

    return rl;

}









// AFFICHAGEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEE

void afficher_mac(adresse_mac mac)
{
    for (int i = 0; i < 6; i++)
    {
        printf("%02X", mac.octets[i]);
        if (i < 5) printf(":");
    }
}
 
void afficher_ipv4(adresse_ipv4 ip)
{
    printf("%d.%d.%d.%d",
           ip.octets[0], ip.octets[1],
           ip.octets[2], ip.octets[3]);
}
 
void afficher_table(const table_commutation *t)
{
    printf("  +--------------------------+--------+\n");
    printf("  | Adresse MAC              |  Port  |\n");
    printf("  +--------------------------+--------+\n");
    
    if (t->nb_entrees == 0)
    {
        printf("  | (table vide)             |        |\n");
    }
    else
    {
        for (int i = 0; i < MAX_ENTREES_TABLE; i++)
        {
            if (t->entrees[i].valide)
            {
                printf("  | ");
                
                afficher_mac(t->entrees[i].mac);
                
                printf(" |  %4d  |\n", t->entrees[i].port);
            }
        }
    }
    
    printf("  +--------------------------+--------+\n");
}
 
void afficher_hote(const hote *h)
{
    printf("  [STATION]\n");
    printf("  MAC : ");
    
    afficher_mac(h->mac);
    
    printf("\n  IP  : ");
    
    afficher_ipv4(h->ip);
    
    printf("\n");
}
 
void afficher_commutateur(const commutateur *c)
{
    printf("  [COMMUTATEUR]\n");
    printf("  MAC      : ");
    
    afficher_mac(c->mac);
    
    printf("\n  Ports    : %d", c->nbPorts);
    printf("\n  Priorité : %d\n", c->priorite);
    printf("  Table de commutation (%d entrée(s)) :\n", c->table.nb_entrees);
    
    afficher_table(&c->table);
}
 
void afficher_equipement(const equipement *e)
{
    switch (e->type)
    {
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