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
#include <net/if.h>

#include "consensus/supervise.h"

#include "messages.h"
#include "structures/structures-fonctions.h"



void print_adresse_sup(struct sockaddr_in6 *addr){
    char ip_str[INET6_ADDRSTRLEN];

    if(inet_ntop(AF_INET6, &addr->sin6_addr, ip_str, sizeof(ip_str)) == NULL){
        perror("Erreur lors de l'utilisation de inet_ntop");
        return;
    }

    printf("Adresse IP : [%s], Port : %d\n", ip_str, ntohs(addr->sin6_port));
}



void reception_consensus(int socketEnchere,int *code, int *cpt){
    
    uint8_t buff[1024] = {0};   
    struct message *reponse = NULL;
    
    ssize_t length = recvfrom(socketEnchere,buff,sizeof(buff),0,NULL,NULL);
    if(length<0){
        perror("Erreur de Lecture d'un message de Code 2 ou 20");
    }

    reponse = reseau_to_structure(buff);
    if(reponse->code==2){
        *code = 1;
        *cpt = *cpt + 1;
    }

    else if(reponse->code==20){
        *cpt = *cpt + size_liste_pairs(reponse->message->consensus->liste_pairs);
    }

    if(reponse != NULL) {
        free_message(reponse);
    }

    //VALIDATION SÉCURITÉ
}

int supervise_consensus(uint16_t id,int socketUdp,int socketEnchere, struct sockaddr_in6 *addr_superviseur,uint8_t *messagerecv,size_t length_messagerecv, struct liste_infos *infos){

    //TODO : Sécurité création de la signature 

    size_t length;

    uint8_t *message_to_send = create_consensus_peer_message(&length, id, messagerecv, length_messagerecv);
    if(message_to_send == NULL) {
        return -1;
    }

    int env = sendto(socketUdp, message_to_send, length, 0, (struct sockaddr *)addr_superviseur, sizeof(*addr_superviseur));
    
    // IMPORTANT: Libérer le message après l'envoi
    free(message_to_send);
    
    if (env < 0){
        perror("echec de sendto.");
        return -1;
        }

    fd_set initial, tempfds;
    FD_ZERO(&initial);
    FD_ZERO(&tempfds);
    FD_SET(socketEnchere, &initial);
    struct timeval timeout, temptime;
    
    tempfds = initial;
    timeout.tv_sec = 20;
    timeout.tv_usec = 0;
    int receivecode2 = 0;

    int cpt = 0;

    while(1){
        if(cpt == size_liste_infos(infos) - 1) break;
        tempfds = initial;
        temptime = timeout;

        int ready = select(socketEnchere + 1, &tempfds, NULL, NULL, &temptime);
        if(ready==0){
            break;
        }
        if(ready == -1){
            goto error;
        }
        else if(ready > 0){
            if(FD_ISSET(socketEnchere, &tempfds)){       
                reception_consensus(socketEnchere,&receivecode2, &cpt);
                if(receivecode2){
                    timeout.tv_sec = 1;
                }
            }
        }
    }

    if(receivecode2==0){
        // ON FAIT la partie g) on redemande un envoie 
    }

    return 0;

    error : return -1;
}