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
    unsigned char octets[6];   
}adresse_mac;

typedef struct{
    unsigned char octets[4];
}adresse_ipv4;

typedef struct{
    adresse_mac mac;
    adresse_ipv4 ip;
}hote;

typedef struct{
    adresse_mac mac;
    int nbPorts;
    int priorite;
    //table de commutation a initialisée mais en attendant :
    int table;
}commutateur;

typedef struct {
    enum { TYPE_HOTE, TYPE_COMMUTATEUR } type;
    union {
        hote     ht;
        commutateur com;
    };
} equipement;

equipement creer_hote(adresse_mac mac, adresse_ipv4 ip) {
    equipement eq;
    eq.type   = TYPE_HOTE;
    eq.ht.mac = mac;
    eq.ht.ip  = ip;
    return eq;
}

equipement creer_commutateur(adresse_mac mac, int nb_ports, int priorite) {
    equipement eq;
    eq.type         = TYPE_COMMUTATEUR;
    eq.com.mac      = mac;
    eq.com.nbPorts  = nb_ports;
    eq.com.priorite = priorite;
}

void afficher_mac(adresse_mac mac){
    for(int i = 0; i < 6; i++){
        printf("%02X", mac.octets[i]); // %02X = format d'affichage pour l'hexadecimal
        if(i<5){printf(":");}
    }
}

void afficher_ipv4(adresse_ipv4 ip){
        printf("%d.%d.%d.%d", ip.octets[0], ip.octets[1], ip.octets[2], ip.octets[3]);
}

void afficher_hote(hote h) {
    printf("Hôte :\n");
    printf("  MAC : ");
    afficher_mac(h.mac);
    printf("\n  IP  : ");
    afficher_ipv4(h.ip);
    printf("\n");
}

void afficher_commutateur(commutateur c) {
    printf("Commutateur :\n");
    printf("  MAC        : ");
    afficher_mac(c.mac);
    printf("\n  Nb ports   : %d", c.nbPorts);
    printf("\n  Priorité   : %d", c.priorite);
    printf("\n  Table      : %d\n", c.table);
}

void afficher_equipement(equipement e) {
    switch (e.type) {
        case TYPE_HOTE:
            afficher_hote(e.ht);
            break;

        case TYPE_COMMUTATEUR:
            afficher_commutateur(e.com);
            break;

        default:
            printf("Type d'équipement inconnu.\n");
    }
}



