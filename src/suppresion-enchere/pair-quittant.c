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

int envoi_desistement_enchere(int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, struct liste_infos *infos){
    size_t length;
    uint8_t *message = create_quit(&length, id);
    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message pour quitter l'enchere !\n");
        goto error;
    }
    if(sendto(sock_perso_udp, message, length, 0, (struct sockaddr *) &addr_enchere, sizeof(addr_enchere)) < 0){
        perror("Erreur lors de l'envoi du message pour quitter l'enchère");
        goto error;
    }

    //TODO : METTRE EN PLACE LE PROCESSUS DE CONSENSUS (En argument le message et sa longueur)
    consensus_superviseur(id, sock_perso_udp, "Sekou", &addr_enchere, message, length, infos);

    free(message);
    return 0;

    error:
        if(message != NULL) free(message);
        return -1;
}