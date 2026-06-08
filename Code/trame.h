#include "type.h" 

typedef struct {
    adresse_mac    destination;      //  champ "destination"
    adresse_mac    source;           //  champ "source"
} trame_ethernet;

trame_ethernet creer_trame(adresse_mac src, adresse_mac dest);