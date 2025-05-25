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
    puts("j'ai reçu un message ! l'eau est revenue");
    if(length<0){
        perror("Erreur de Lecture d'un message de Code 2 ou 20");
    }

    printf("Contenu brut du message (%zu octets) :\n",length);
    for(int i = 0; i < length; i++) {
        printf("%02x ", buff[i]);
        if((i + 1) % 16 == 0) printf("\n"); // Nouvelle ligne tous les 16 octets
    }
    printf("\n");


    reponse = reseau_to_structure(buff);
    if(reponse->code==2){
        printf("Reception d'un message de Code 2\n");
        *code = 1;
        *cpt = *cpt + 1;
    }

    else if(reponse->code==20){
        printf("Reception d'un message de Code 20\n");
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
    printf("On envoie à \n");
    print_adresse_sup(addr_superviseur);

    uint8_t *message_to_send = create_consensus_peer_message(&length, id, messagerecv, length_messagerecv);
    if(message_to_send == NULL) {
        return -1;
    }

    printf("envoi de la rep\n");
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
    struct timeval timeout;
    
    tempfds = initial;
    timeout.tv_sec = 20;
    timeout.tv_usec = 0;
    int receivecode2 = 0;

    int cpt = 0;

    while(1){
        if(cpt == size_liste_infos(infos) - 1) break;
        tempfds = initial;
        timeout.tv_sec = 20;
        timeout.tv_usec = 0;

        int ready = select(socketEnchere + 1, &tempfds, NULL, NULL, &timeout);
        if(ready==0){
            printf("Le temps est écoulé\n");
            break;
        }
        if(ready == -1){
            fprintf(stderr, "Erreur lors de la sélection des socket pour attendre code 2");
            goto error;
        }
        else if(ready > 0){
            if(FD_ISSET(socketEnchere, &tempfds)){       
                reception_consensus(socketEnchere,&receivecode2, &cpt);
            }
        }
    }

    if(receivecode2==0){
        // ON FAIT la partie g) on redemande un envoie 
    }

    return 0;

    error : return -1;
}