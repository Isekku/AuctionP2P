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

int initier_vente(int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, int cpt, int prix, struct liste_encheres **encheres_actif, uint32_t *numvSupervise, int *isSuperviseur,struct liste_infos * infos){
    puts("Bon, je vais initialiser la vente ! Et devenir le superviseur de la mort qui tue !");

    size_t length;
    uint32_t numv = (id << 16) | (cpt + 1);
    uint8_t *message = create_selling_message(&length, 8, id, numv, prix);
    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message d'initialisation de vente\n");
        goto error;
    }

    if(sendto(sock_perso_udp, message, length, 0, (struct sockaddr *) &addr_enchere, sizeof(addr_enchere)) < 0){
        perror("Erreur lors de l'envoi du message de code 8");
        goto error;
    }
    //TODO : METTRE EN PLACE LE PROCESSUS DE CONSENSUS (En argument le message et sa longueur)
    consensus_superviseur(id, sock_perso_udp, "Sekou", &addr_enchere, message, length, infos);

    add_suivant_liste_encheres(encheres_actif, numv, prix, id);

    *numvSupervise = numv;
    *isSuperviseur = 1;

    free(message);
    return 1;
    error:
        if(message != NULL) free(message);
        return -1;
}

int verifier_validite_nouveau_prix(int sock_perso_udp, int id, struct sockaddr_in6 addr_enchere, struct liste_encheres **enchere_actifs, struct enchere *reponse, struct liste_infos *infos){
    puts("J'ai reçu une proposition, je fais voir si elle est valide ou pas");
    puts("are you ready");

    struct prix_dominant *prix_dom = retourne_liste_prix_liste_enchere(*enchere_actifs, reponse->numero);
    if (prix_dom == NULL) {
        fprintf(stderr, "Erreur : enchère avec numéro %u non trouvée\n", reponse->numero);
        return -1;
    }
    uint32_t prix_actuel = prix_dom->prix;

    size_t length;
    uint8_t *message = NULL;

    if(prix_actuel == reponse->prix){
        if((message = create_selling_message(&length, 14, reponse->id, reponse->numero, reponse->prix)) == NULL){
            fprintf(stderr, "Erreur lors de la création du message de code 14\n");
            goto error;
        }
    }
    else if(prix_actuel > reponse->prix){
        if((message = create_selling_message(&length, 15, reponse->id, reponse->numero, reponse->prix)) == NULL){
            fprintf(stderr, "Erreur lors de la création du message de code 14\n");
            goto error;
        }
    }
    else{
        if((message = create_selling_message(&length, 10, reponse->id, reponse->numero, reponse->prix)) == NULL){
            fprintf(stderr, "Erreur lors de la création du message de code 14\n");
            goto error;
        }
        change_prix_liste_encheres(enchere_actifs, reponse->numero, reponse->prix, reponse->id);
    }

    if(sendto(sock_perso_udp, message, length, 0, (struct sockaddr *) &addr_enchere, sizeof(addr_enchere)) < 0){
        perror("Erreur lors de l'envoi du message vérifiant la validité du nouveau prix");
        goto error;
    }

    //TODO : METTRE EN PLACE LE PROCESSUS DE CONSENSUS (En argument le message et sa longueur)
    consensus_superviseur(id, sock_perso_udp, "Sekou", &addr_enchere, message, length, infos);

    puts("Message envoyé avec succès. Peut-être l'enchère à été mis à jour");
    free(message);
    return 0;

    error:
        if(message != NULL) free(message);
        return -1;
}