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

#include "gestion-pair-perdu/disparition-superviseur.h"

#include "messages.h"

#include "rejoindre-enchere/nouveau-pair.h"
#include "rejoindre-enchere/pair-deja-present.h"

#include "structures/structures-affichage.h"
#include "structures/structures-fonctions.h"
#include "structures/structures-message.h"

#include "consensus/superviseur.h"

int disparition_superviseur(int sock_perso, int sock_enchere, struct sockaddr_in6 addr_enchere, int id, uint32_t numv, struct liste_infos *infos, int code){
    struct message *reponse = NULL;

    size_t length;
    uint8_t *message = create_supervisor_disappearance(&length, id, numv, code);
    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message de code 16\n");
        goto error;
    }

    if(sendto(sock_perso, message, length, 0, (struct sockaddr *) &addr_enchere, sizeof(addr_enchere)) < 0){
        perror("Erreur lors de l'envoi du message de code 16");
        goto error;
    }

    fd_set readfds, temp;
    struct timeval timeout;

    FD_ZERO(&readfds);
    FD_SET(sock_enchere, &readfds);

    consensus_superviseur(id, sock_perso, (uint8_t *) "Sekou", &addr_enchere, message, length, infos);

    free(message);
    free_message(reponse);
    return 1;

    error:
        if(message != NULL) free(message);
        if(reponse != NULL) free_message(reponse);
        return -1;
}