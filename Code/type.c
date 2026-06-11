#include "type.h"

/* ============================================================
   type.c — fonctions de création et d'affichage des équipements
   ============================================================ */

/* --- Création d'une station ------------------------------ */

equipement creer_hote(adresse_mac mac, adresse_ipv4 ip)
{
    equipement eq;
    eq.type   = TYPE_HOTE; // on marque l'équipement comme étant une station
    eq.ht.mac = mac;
    eq.ht.ip  = ip;
    return eq;
}

/* Création d'un switch */

equipement creer_commutateur(adresse_mac mac, int nb_ports, int priorite)
{
    equipement eq;
    eq.type         = TYPE_COMMUTATEUR; // on marque l'équipement comme étant un switch
    eq.com.mac      = mac;
    eq.com.nbPorts  = nb_ports;
    eq.com.priorite = priorite;

    eq.com.table.nb_entrees = 0; // table vide au démarrage : personne n'est encore connu

    /* initialiser toutes les cases de la table à "vide" */
    for (int i = 0; i < MAX_ENTREES_TABLE; i++)
        eq.com.table.entrees[i].valide = 0; // 0 = case libre

    return eq;
}

/* Création d'un réseau local */

reseau_local creer_reseauLocal(const char *nom)
{
    reseau_local rl;

    strncpy(rl.nom, nom, sizeof(rl.nom) - 1); // copie le nom sans dépasser le tableau
    rl.nom[sizeof(rl.nom) - 1] = '\0';         // forcer le caractère de fin de chaîne

    rl.nb_equipements = 0; // réseau vide au départ

    return rl;
}

/* ============================================================
   Affichage
   ============================================================ */

/* Affiche une adresse MAC en notation hexadécimale : AA:BB:CC:DD:EE:FF */
void afficher_mac(adresse_mac mac)
{
    for (int i = 0; i < 6; i++) {
        printf("%02X", mac.octets[i]); // %02X = 2 chiffres hex en majuscule
        if (i < 5) printf(":");        // séparateur entre les octets
    }
}

/* Affiche une adresse IPv4 en notation décimale pointée : 192.168.1.1 */
void afficher_ipv4(adresse_ipv4 ip)
{
    printf("%d.%d.%d.%d",
           ip.octets[0], ip.octets[1],
           ip.octets[2], ip.octets[3]);
}

/* Affiche la table de commutation d'un switch sous forme de tableau */
void afficher_table(const table_commutation *t)
{
    printf("  +-------------------+--------+\n");
    printf("  | Adresse MAC       |  Port  |\n");
    printf("  +-------------------+--------+\n");

    if (t->nb_entrees == 0) {
        printf("  | (table vide)      |        |\n");
    } else {
        for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
            if (t->entrees[i].valide) {
                // formatter la MAC dans un buffer pour pouvoir l'aligner
                char buf[18];
                adresse_mac m = t->entrees[i].mac;
                snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
                         m.octets[0], m.octets[1], m.octets[2],
                         m.octets[3], m.octets[4], m.octets[5]);
                printf("  | %-17s | %6d |\n", buf, t->entrees[i].port);
            }
        }
    }
    printf("  +-------------------+--------+\n");
}

/* Affiche une station avec sa MAC et son IP */
void afficher_hote(const hote *h)
{
    printf("  [STATION]\n");
    printf("  MAC : ");
    afficher_mac(h->mac);
    printf("\n  IP  : ");
    afficher_ipv4(h->ip);
    printf("\n");
}

/* Affiche un switch avec sa MAC, son nombre de ports,
   sa priorité STP et sa table de commutation */
void afficher_commutateur(const commutateur *c)
{
    printf("  [COMMUTATEUR]\n");
    printf("  MAC      : ");
    afficher_mac(c->mac);
    printf("\n  Ports    : %d", c->nbPorts);
    printf("\n  Priorite : %d\n", c->priorite);
    printf("  Table de commutation (%d entree(s)) :\n", c->table.nb_entrees);
    afficher_table(&c->table);
}

/* Affiche un équipement selon son type (station ou switch) */
void afficher_equipement(const equipement *e)
{
    switch (e->type) {
        case TYPE_HOTE:        afficher_hote(&e->ht);   break;
        case TYPE_COMMUTATEUR: afficher_commutateur(&e->com); break;
        default: printf("  [Type inconnu]\n");
    }
}