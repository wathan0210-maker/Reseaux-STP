#include <stdio.h>
#include "type.h"

int main(void)
{
    equipement e1 = creer_hote(
        (adresse_mac){{0x00,0x1A,0x2B,0x3C,0x4D,0x5E}},
        (adresse_ipv4){{192,168,1,10}}
    );

    equipement e2 = creer_commutateur(
        (adresse_mac){{0xAA,0xBB,0xCC,0xDD,0xEE,0xFF}},
        12,
        1
    );

    afficher_equipement(&e1);

    printf("\n");

    afficher_equipement(&e2);

    return 0;
}