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
#include "../include/messages.h"


void print_adresse_sup(struct sockaddr_in6 *addr){
    char ip_str[INET6_ADDRSTRLEN];

    if(inet_ntop(AF_INET6, &addr->sin6_addr, ip_str, sizeof(ip_str)) == NULL){
        perror("Erreur lors de l'utilisation de inet_ntop");
        return;
    }

    printf("Adresse IP : [%s], Port : %d\n", ip_str, ntohs(addr->sin6_port));
}

int supervise_consensus(uint16_t id, int socketUdp, struct sockaddr_in6 *addr_superviseur, u_int8_t *messagerecv, size_t length_messagerecv){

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

    return 0;
}