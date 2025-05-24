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

int envoi_proposition(int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, int numv, int prix, struct liste_infos *infos){
    printf("Je vais envoyer une proposition d'enchère à la vente n°%d\n", numv);

    size_t length;
    uint8_t *message = create_selling_message(&length, 9, id, numv, prix);
    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création de message à une enchère déjà lancé de code 9\n");
        goto error;
    }

    if(sendto(sock_perso_udp, message, length, 0, (struct sockaddr *) &addr_enchere, sizeof(addr_enchere)) < 0){
        perror("Erreur lors de l'envoi du message vérifiant la validité du nouveau prix");
        goto error;
    }
    //TODO : METTRE EN PLACE LE PROCESSUS DE CONSENSUS (En argument le message et sa longueur)
    consensus_superviseur(id, sock_perso_udp, "Sekou", &addr_enchere, message, length, infos);

    free(message);
    return 1;

    error:
        if(message != NULL) free(message);
        return -1;
}

int mise_en_place_enchere(struct liste_encheres **encheres_actif, struct enchere *reponse){
    printf("Je vais mettre dans ma liste la nouvelle enchère %d avec comme prix initial %d\n", reponse->numero, reponse->prix);

    if(add_suivant_liste_encheres(encheres_actif, reponse->numero, reponse->prix, reponse->id) == -1){
        fprintf(stderr, "Erreur lors de l'ajout du nouvel enchère dans la liste des enchères actifs");
        goto error;
    }

    return 1;

    error:
        return -1;
}

int mise_a_jour_enchere(struct liste_encheres **enchere_actifs, struct enchere *reponse){
    printf("Je vais mettre à jour le prix de l'enchère !\n");

    if(change_prix_liste_encheres(enchere_actifs, reponse->numero, reponse->prix, reponse->id) == 0) puts("Bah, y'avait même pas l'enchère qui existait voyons !");
    else puts("C'est bon le prix à changé ! (et pas le football)");

    return 1;
}