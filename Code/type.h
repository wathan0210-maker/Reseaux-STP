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
}station;

typedef struct{
    adresse_mac mac;
    int nbPorts;
    int priorite;
    //table de commutation a initialisée mais en attendant :
    int table;
}commutateur;

typedef struct{
    
}reseau;

typedef struct {
    enum { TYPE_STATION, TYPE_COMMUTATEUR } type;
    union {
        station     sta;
        commutateur com;
    };
} equipement;





