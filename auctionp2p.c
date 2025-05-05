#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "include/messages.h"
#include "include/rejoindre_enchere.h"
#include "include/structures/structures-affichage.h"
#include "include/structures/structures-fonctions.h"
#include "include/structures/structures-message.h"

#define BUF_SIZE 1024

int main(int argc, char **argv){
    if(argc != 6){
        fprintf(stderr, "Usage: %s <adresse_personnelle> <port_personnel> <addresse_liaison> <port_liaison> <adresse_enchere> <port_enchere>");
        return EXIT_FAILURE;
    }

/*Partie initialisation des variables*/

    char *addr_perso_ip;
    uint16_t port_perso;
    int sock_perso_tcp;
    int sock_perso_udp;
    struct sockaddr_in6 addr_perso;

    char *addr_liaison_ip;
    uint16_t port_liaison;
    int sock_liaison;
    struct sockaddr_in6 addr_liaison;
    struct ipv6_mreq mreq_liaison;

    char *addr_enchere_ip;
    uint16_t port_enchere;
    int sock_enchere;
    struct sockaddr_in6 addr_enchere;
    struct ipv6_mreq mreq_enchere;

    uint8_t buffer[BUF_SIZE];

    int id;

/*Partie adresse personnelles + id*/
    
    addr_perso_ip = argv[1];
    port_perso = atoi(argv[2]);

    if((sock_perso_tcp = socket(AF_INET6, SOCK_STREAM, 0)) < 0){
        perror("Erreur lors de la création de la scoket perso en mode tcp");
        goto error;
    }
    if((sock_perso_udp = socket(AF_INET6, SOCK_DGRAM, 0)) < 0){
        perror("Erreur lors de la création de la socket perso en mode ucp");
        goto error;
    }

    memset(&addr_perso, 0, sizeof(addr_perso));
    addr_perso.sin6_family = AF_INET6;
    addr_perso.sin6_port = htons(port_perso);
    addr_perso.sin6_addr = in6addr_any;

    if(bind(sock_perso_tcp, (struct sockaddr_in *) &addr_perso, sizeof(addr_perso)) == 0){
        perror("Erreur lors du bind de la socket perso en mode tcp");
        goto error;
    }

    if(bind(sock_perso_udp, (struct sockaddr_in *) &addr_perso, sizeof(addr_perso)) == 0){
        perror("Erreur lors de bind de la socket perso en mode udp");
        goto error;
    }

/*Partie liaison*/

    addr_liaison_ip = argv[3];
    port_liaison = atoi(argv[4]);

    memset(&addr_liaison, 0, sizeof(addr_liaison));
    addr_liaison.sin6_family = AF_INET6;
    addr_liaison.sin6_addr = in6addr_any;
    addr_liaison.sin6_port = htons(port_liaison);
    
    inet_pton(AF_INET6, addr_liaison_ip, &mreq_liaison.ipv6mr_multiaddr);
    mreq_liaison.ipv6mr_interface = 0;

    if((sock_liaison = socket(AF_INET6, SOCK_DGRAM, 0)) < 0){
        perror("Erreur lors de la création de la socket");
        goto error;
    }

    if(setsockopt(sock_liaison, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq_liaison, sizeof(mreq_liaison)) < 0){
        perror("Erreur lors de l'abonnement au groupe multicast");
        goto error;
    }

    if(bind(sock_liaison, (struct sockaddr *)&addr_liaison, sizeof(addr_liaison)) < 0){
        perror("Erreur lors du bind");
        goto error;
    }

/*Partie enchère*/

    addr_enchere_ip = argv[5];
    port_enchere = atoi(argv[6]);

    memset(&addr_enchere, 0, sizeof(addr_enchere));
    addr_enchere.sin6_family = AF_INET6;
    addr_enchere.sin6_addr = in6addr_any;
    addr_enchere.sin6_port = htons(port_enchere);
    
    inet_pton(AF_INET6, addr_enchere_ip, &mreq_enchere.ipv6mr_multiaddr);
    mreq_enchere.ipv6mr_interface = 0;

    if((sock_enchere = socket(AF_INET6, SOCK_DGRAM, 0)) < 0){
        perror("Erreur lors de la création de la socket");
        goto error;
    }
    if(setsockopt(sock_enchere, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq_enchere, sizeof(mreq_enchere)) < 0){
        perror("Erreur lors de l'abonnement au groupe multicast");
        goto error;
    }

    if(bind(sock_enchere, (struct sockaddr *)&addr_enchere, sizeof(addr_enchere)) < 0){
        perror("Erreur lors du bind");
        goto error;
    }

/*Autres*/

    struct liste_infos * infos;
    int join = rejoindre_enchere(sock_liaison, infos, &id);
    if(join == -1) goto error;
    else{
        while(1){
            struct sockaddr_in6 nouveau;
            if((recvfrom(sock_liaison, buffer, BUF_SIZE, 0, &nouveau, sizeof(nouveau))) < 0){
                perror("Erreur lors de la réception d'un message d'une nouvelle pair dans liaison");
                goto error;
            }
            struct message *reponse = reseau_to_structure(buffer);
            if(reponse -> code == 3){
                if((nouveau_participant(sock_liaison, id, nouveau)) == -1){
                    goto error;
                }
            }
        }
    }

    error:

}