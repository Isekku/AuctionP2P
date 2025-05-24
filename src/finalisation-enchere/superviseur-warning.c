#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h> 
#include <sys/time.h>  
#include <unistd.h>   

#include "../../include/messages.h"

#include "../../include/rejoindre-enchere/nouveau-pair.h"
#include "../../include/rejoindre-enchere/pair-deja-present.h"

#include "../../include/structures/structures-affichage.h"
#include "../../include/structures/structures-fonctions.h"
#include "../../include/structures/structures-message.h"

#include "../../include/consensus/superviseur.h"

#define BUFSIZE 1024

int envoi_warning(int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, int numv, struct liste_encheres *encheres_actifs, struct liste_infos *infos){
    puts("Bon, personne ne m'a envoyé de proposition ! J'vais m'énerver je vais leur envoyer un avertissement...");

    size_t length;
    uint8_t *message = create_selling_message(&length, 11, id, numv, retourne_liste_prix_liste_enchere(encheres_actifs, numv)->prix);    if(message == NULL){
        goto error;
    }

    if(sendto(sock_perso_udp, message, length, 0, (struct sockaddr *) &addr_enchere, sizeof(addr_enchere)) < 0){
        perror("Erreur lors de l'envoi du message de code 11\n");
        goto error;
    }

    //TODO : METTRE EN PLACE LE PROCESSUS DE CONSENSUS (En argument le message et sa longueur)
    consensus_superviseur(id, sock_perso_udp, "Sekou", &addr_enchere, message, length,infos);

    free(message);
    return 1;

    error:
        if(message != NULL) free(message);
        return -1;
}

int envoi_fin_enchere(int sock_perso_udp, int id, struct sockaddr_in6 addr_enchere, int numv, struct liste_encheres **encheres_actifs, struct liste_infos *infos){
    puts("Bon bah y'a personne qui a les corrones de mettre plus donc il y'a un gagnant !");

    struct prix_dominant *gagnant = retourne_liste_prix_liste_enchere(*encheres_actifs, numv);
    printf("Il s'agit de : %u, qui remporte l'enchère parce qu'il a mis %u euros en jeu !\n", gagnant->id, gagnant->prix);

    size_t length;
    uint8_t *message = create_selling_message(&length, 12, gagnant->id, numv, gagnant->prix);
    if(message == NULL){
        fprintf(stderr, "Erreur lors de l'envoi du code 12\n");
        goto error;
    }

    if(sendto(sock_perso_udp, message, length, 0,(struct sockaddr *) &addr_enchere, sizeof(addr_enchere)) < 0){
        perror("Erreur lors de l'envoi du message de code 12");
        goto error;
    }

    //TODO : METTRE EN PLACE LE PROCESSUS DE CONSENSUS (En argument le message et sa longueur)
    consensus_superviseur(id, sock_perso_udp, "Sekou", &addr_enchere, message, length,infos);

    remove_suivant_liste_encheres(encheres_actifs, numv);

    free(message);
    free(gagnant);
    return 1;

    error:
        if(message != NULL) free(message);
        free(gagnant);
        return -1;
}