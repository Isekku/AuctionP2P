#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "../include/messages.h"
#include "../include/structures/structures-affichage.h"
#include "../include/structures/structures-fonctions.h"
#include "../include/structures/structures-message.h"

#define BUFSIZE 1024

struct liste_infos *reception_info(int sock, fd_set initial){
    fd_set tempfds;
    struct liste_infos *info = NULL;
    do{
        uint8_t mess_recv[BUFSIZE];
        if(recvfrom(sock, mess_recv, BUFSIZE, 0, NULL, NULL) < 0) goto error;
        struct message *reponse = reseau_to_structure(mess_recv);
        afficher_message(reponse);
        if(reponse->code == 4){
            struct rejoindre_enchere *message = reponse->message->rejoindre_enchere;
            add_suivant_liste_info(info, message->info);
        }
        tempfds = initial;
    }
    while(select(sock+1, &tempfds, NULL, NULL, NULL));
    return info;

    error:
        free_liste_infos(info);
        return NULL;
}

int rejoindre_enchere(int sockfd, struct liste_infos **infos, int *id){
    ssize_t length;
    uint8_t *mess = create_join_request(&length);

    if(sendto(sockfd, mess, length, 0, NULL, NULL) < 0){
        perror("Erreur lors de l'envoi du message");
        goto error;
    }

    fd_set initial, tempfds;
    FD_ZERO(&initial);
    FD_SET(sockfd, &initial);

    struct timeval timeout;
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;

    for(int i = 0; i < 3; i++){
        tempfds = initial;
        int ready = select(sockfd + 1, &tempfds, NULL, NULL, &timeout);
        if(ready == -1) goto error;
        else if(ready == 1){
            if((*infos = reception_info(sockfd, initial)) == NULL) goto error;
            return 1;
        }
    }

    *id = 1;
    return 2;

    error:
        free_message(mess);
        return -1;
}

int nouveau_participant(int sockfd, int id, struct sockaddr_in6 addr){
    struct sockaddr_in6 addr_nouv;
    socklen_t nouv_len;
    memset(&addr_nouv, 0, sizeof(addr_nouv));

    uint8_t mess_recv[BUFSIZE];
    if(recvfrom(sockfd, mess_recv, BUFSIZE, 0, &addr_nouv, &nouv_len) < 0) goto error;

    struct message *reponse = reseau_to_structure(mess_recv);
    afficher_message(reponse);
    if(reponse->code == 3){
        size_t length;
        uint8_t *mess = create_join_response(&length, id, &addr);

        if((sendto(sockfd, mess, length, 0, &addr, sizeof(addr))) < 0){
            perror("Erreur lors de l'envoi des informations au nouveau pair");
            goto error;
        }
    }

    return 0;

    error:
        return -1;
}