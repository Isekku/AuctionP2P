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

#include "../include/messages.h"
#include "../include/structures/structures-affichage.h"
#include "../include/structures/structures-fonctions.h"
#include "../include/structures/structures-message.h"

#define BUFSIZE 1024

void print_adresse_2(struct sockaddr_in6 *addr){
    char ip_str[INET6_ADDRSTRLEN];

    if(inet_ntop(AF_INET6, &addr->sin6_addr, ip_str, sizeof(ip_str)) == NULL){
        perror("Erreur lors de l'utilisation de inet_ntop");
        return;
    }

    printf("Adresse IP : [%s], Port : %d\n", ip_str, ntohs(addr->sin6_port));
}

struct liste_infos *reception_info(int sock, fd_set initial){
    puts("Réception des infos des pairs");
    fd_set tempfds;
    struct liste_infos *info = NULL;
    struct timeval timeout;

    do{
        timeout.tv_sec = 3;
        timeout.tv_usec = 0;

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
    while(select(sock+1, &tempfds, NULL, NULL, &timeout) > 0);
    return info;

    error:
        free_liste_infos(info);
        return NULL;
}

int rejoindre_enchere(int sock_perso, struct sockaddr_in6 addr_liaison, struct liste_infos **infos, int *id){
    puts("Envoie une demande pour rejoindre l'enchère");

    size_t length;
    uint8_t *mess = create_join_request(&length);

    printf("Envoie du message à : ");
    print_adresse_2(&addr_liaison);
    
    if(sendto(sock_perso, mess, length, 0, (struct sockaddr *) &addr_liaison, sizeof(addr_liaison)) < 0){
        perror("Erreur lors de l'envoi du message");
        goto error;
    }

    puts("Message de code 3 envoyé !");

    fd_set initial, tempfds;
    FD_ZERO(&initial);
    FD_ZERO(&tempfds);
    FD_SET(sock_perso, &initial);

    struct timeval timeout;

    for(int i = 0; i < 3; i++){
        printf("Tentative %d en cours...\n", i+1);
        tempfds = initial;
        timeout.tv_sec = 2;
        timeout.tv_usec = 0;

        int ready = select(sock_perso + 1, &tempfds, NULL, NULL, &timeout);
        if(ready == -1){
            fprintf(stderr, "Erreur lors de la sélection des socket pour rejoindre enchère");
            goto error;
        }
        else if(ready > 0){
            if(FD_ISSET(sock_perso, &tempfds)){
                if((*infos = reception_info(sock_perso, initial)) == NULL) goto error;
                return 1;
            }
        }
    }

    printf("Pas de système d'enchère mis en place, donc mise en place d'un nouveau\n");
    *id = 1;
    return 2;

    error:
        free(mess);
        return -1;
}

int nouveau_participant(int sock_perso, int id, struct sockaddr_in6 addr_perso, struct sockaddr_in6 nouveau){

    size_t length;
    uint8_t *mess = create_join_response(&length, id, &addr_perso);
    
    if((sendto(sock_perso, mess, length, 0,(struct sockaddr *) &nouveau, sizeof(nouveau))) < 0){
        perror("Erreur lors de l'envoi des informations au nouveau pair");
        goto error;
    }

    puts("Message avec information personnel envoyé avec succès !");

    return 0;

    error:
        return -1;
}