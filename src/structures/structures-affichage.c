#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h> 

#include "structures/structures-affichage.h"

#include "structures/structures-message.h"

/** Fonction d'affichage pour une structure consensus_pair */
void afficher_consensus_pair(struct consensus_pair *pair) {
    if(pair != NULL) {
        printf("Consensus Pair:\n");
        printf("  ID: %u\n", pair->id);
        printf("  Signature: %s\n", pair->sig ? pair->sig : "(null)");
    }
}

/** Fonction d'affichage pour une liste de consensus_pair (liste_pairs) */
void afficher_liste_pairs(struct liste_pairs *liste) {
    while (liste != NULL) {
        afficher_consensus_pair(liste->pair);
        liste = liste->suivant;
    }
}

/** Fonction d'affichage pour une structure consensus */
void afficher_consensus(struct consensus *cons) {
    if(cons != NULL) {
        printf("Consensus:\n");
        afficher_consensus_pair(cons->pair);
        printf("  Message: %s\n", cons->mess ? cons->mess : "(null)");
        printf("  Liste des pairs:\n");
        afficher_liste_pairs(cons->liste_pairs);
    }
}

/** Fonction d'affichage pour une structure info */
void afficher_info(struct info inf) {
    printf("Info:\n");
    printf("  ID: %u\n", inf.id);

    char ip_str[INET6_ADDRSTRLEN];
    if (inet_ntop(AF_INET6, &inf.ip, ip_str, sizeof(ip_str)) != NULL) {
        printf("  IP: %s\n", ip_str); 
    } else {
        printf("  IP: erreur lors de la conversion\n");
    }

    printf("  Port: %u\n", inf.port);

    printf("  Clé: %s\n", inf.cle);
}

/** Fonction d'affichage pour une liste d'info (liste_infos) */
void afficher_liste_infos(struct liste_infos *liste) {
    while (liste != NULL) {
        afficher_info(liste->info);
        liste = liste->suivant;
    }
}

void afficher_pretty_liste_infos(struct liste_infos *liste) {
    while (liste != NULL) {
        printf("%d", liste->info.id); // ou juste liste->info.id si info n'est pas un pointeur
        if (liste->suivant != NULL) {
            printf(", ");
        }
        liste = liste->suivant;
    }
    printf("]\n");
}

/** Fonction d'affichage pour une structure rejoindre_enchere */
void afficher_rejoindre_enchere(struct rejoindre_enchere *rejoindre) {
    if(rejoindre != NULL) {
        printf("Rejoindre Enchère:\n");
        afficher_info(*rejoindre->info);
        printf("  Liste des infos pairs:\n");
        afficher_liste_infos(rejoindre->info_pairs);
    }
}

/** Fonction d'affichage pour une liste d'ids (liste_ids) */
void afficher_liste_ids(struct liste_ids *liste) {
    while (liste != NULL) {
        printf("  ID: %u\n", liste->id);
        liste = liste->suivant;
    }
}

/** Fonction d'affichage pour une structure enchere */
void afficher_enchere(struct enchere *ench) {
    if (ench != NULL) {
        printf("Enchère:\n");
        printf("  ID: %u\n", ench->id);
        printf("  Numéro: %u\n", ench->numero);
        printf("  Prix: %u\n", ench->prix);
        printf("  Liste des ids pairs:\n");
        afficher_liste_ids(ench->id_pairs);
    }
}

void afficher_liste_prix_dominant(struct prix_dominant *liste_prix) {
    struct prix_dominant *courant = liste_prix;
    if (courant == NULL) {
        printf("Liste prix dominant vide\n");
        return;
    }
    printf("  [id: %u, prix: %u] ", courant->id, courant->prix);
}


void afficher_liste_enchere(struct liste_encheres *encheres){
    struct liste_encheres *courant = encheres;
    while (courant != NULL) {
        printf("Enchère numéro: %u\n", courant->numero);
        printf("Liste des prix dominants : ");
        afficher_liste_prix_dominant(courant->liste_prix);
        puts("");
        courant = courant->suivant;
    }
}

/** Fonction d'affichage pour une structure message */
void afficher_message(struct message *msg) {
    if(msg != NULL) {
        printf("Message:\n");
        printf("  Code: %u\n", msg->code);
        if(msg->code == 1 || msg->code == 2) {
            afficher_consensus(msg->message->consensus);
        }
        else if((msg->code > 3 && msg->code <= 7) || msg->code == 51) {
            afficher_rejoindre_enchere(msg->message->rejoindre_enchere);
        }
        else if(msg->code >= 8 && msg->code <= 18) {
            afficher_enchere(msg->message->enchere);
        }
    }
}
