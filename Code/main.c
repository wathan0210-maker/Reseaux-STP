#include <stdio.h>   
#include <stdlib.h>  
#include <string.h>  

int main() {
    
    equipement e1;
    e1.type = TYPE_HOTE;
    e1.ht.mac = (adresse_mac){ {0x00,0x1A,0x2B,0x3C,0x4D,0x5E} };
    e1.ht.ip  = (adresse_ipv4){ {192,168,1,10} };

    equipement e2;
    e2.type = TYPE_COMMUTATEUR;
    e2.com.mac = (adresse_mac){ {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF} };
    e2.com.nbPorts = 24;
    e2.com.priorite = 32768;
    e2.com.table = 0;

    afficher_equipement(e1);
    printf("\n");
    afficher_equipement(e2);

    

    return 0;
}