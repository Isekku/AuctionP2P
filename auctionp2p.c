#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <net/if.h>

#include "include/messages.h"
#include "include/rejoindre_enchere.h"
#include "include/structures/structures-affichage.h"
#include "include/structures/structures-fonctions.h"
#include "include/structures/structures-message.h"

#define BUF_SIZE 1024

void print_adresse(struct sockaddr_in6 *addr){
    char ip_str[INET6_ADDRSTRLEN];

    if(inet_ntop(AF_INET6, &addr->sin6_addr, ip_str, sizeof(ip_str)) == NULL){
        perror("Erreur lors de l'utilisation de inet_ntop");
        return;
    }

    printf("Adresse IP : [%s], Port : %d\n", ip_str, ntohs(addr->sin6_port));
}

/**
 * Fonction permettant de comparer deux struct sockaddr_in6 et renvoie 1 s'ils sont égaux.
 */
int compare_sockaddr_in6(struct sockaddr_in6 *addr1, struct sockaddr_in6 *addr2) {
    if (memcmp(&addr1->sin6_addr, &addr2->sin6_addr, sizeof(struct in6_addr)) != 0) {
        return 0; 
    }

    if (addr1->sin6_port != addr2->sin6_port) {
        return 0;
    }

    return 1;
}

/**
 * Fonction permettant la création d'une socket avec une ip (optionnel), un port et une adresse multicast (optionnel) fourni en argument.
 * @param ip Une adresse ip (optionnel) fourni en chaîne de caractère ou rien si on préfère in6addr_any.
 * @param port Port voulu pour la socket.
 * @param isMulticast Un entier permettant de savoir si la socket représente une adresse multicast.
 * @param current_addr Pointeur vers où sera stocké la structure sockaddr_in6 créer par la fonction si non null
 * @return -1 si le processus s'est mal passé ou la socket sinon.
 */
int create_socket(char *ip, uint16_t port, int isMulticast, struct sockaddr_in6 *current_addr){
    int sock;

    if((sock = socket(AF_INET6, SOCK_DGRAM, 0)) < 0){
        perror("Erreur lors de la création de la socket");
        return -1;
    }

    struct sockaddr_in6 addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin6_family = AF_INET6;
    addr.sin6_port = htons(port);

    if(ip == NULL) addr.sin6_addr = in6addr_any;
    else {
        if(inet_pton(AF_INET6, ip, &addr.sin6_addr) == 0){
            fprintf(stderr, "Adresse IP (%s) invalides.\n", ip);
            goto error;
        }
        addr.sin6_scope_id = if_nametoindex("lo0");
    }

    int optval = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
        perror("Erreur lors de setsockopt SO_REUSEADDR");
        goto error;
    }

    #ifdef SO_REUSEPORT
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval)) < 0) {
        perror("Erreur lors de setsockopt SO_REUSEPORT");
        goto error;
    }
    #endif

    if(bind(sock, (struct sockaddr *) &addr, sizeof(addr)) < 0){
        fprintf(stderr, "Erreur lors du bind de la socket avec port %u\n", port);
        perror("");
        goto error;
    }

    if(current_addr != NULL) *current_addr = addr;

    if(isMulticast){
        if(ip == NULL){
            fprintf(stderr, "L'IP ne doit pas être nul");
            goto error;
        }

        struct ipv6_mreq mreq;
        if(inet_pton(AF_INET6, ip, &mreq.ipv6mr_multiaddr) == 0){
            fprintf(stderr, "Adresse IP (%s) invalide.\n", ip);
            goto error;
        }
        mreq.ipv6mr_interface = if_nametoindex("lo0");

        if(setsockopt(sock, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq, sizeof(mreq)) < 0){
            perror("Erreur lors de l'abonnement à la socket au groupe multicast");
            goto error;
        }
    }

    return sock;
    error:
        close(sock);
        return -1;
}


int main(int argc, char **argv){
     if(argc != 7){
        fprintf(stderr, "Usage: %s <adresse_personnelle> <port_personnel> <addresse_liaison> <port_liaison> <adresse_enchere> <port_enchere>", argv[0]);
        return EXIT_FAILURE;
    }

    int id;
    uint8_t buffer[BUF_SIZE];

    int sock_perso = -1;
    struct sockaddr_in6 addr_perso;

    int sock_liaison = -1;
    struct sockaddr_in6 addr_liaison;

    int sock_enchere = -1;
    struct sockaddr_in6 addr_enchere;

    if((sock_perso = create_socket(argv[1], atoi(argv[2]), 0, &addr_perso)) == -1) goto error;
    print_adresse(&addr_perso);

    if((sock_liaison = create_socket(argv[3], atoi(argv[4]), 1, &addr_liaison)) == -1) goto error;
    print_adresse(&addr_liaison);

    if((sock_enchere = create_socket(argv[5], atoi(argv[6]), 1, &addr_enchere)) == -1) goto error;
    print_adresse(&addr_enchere);

    struct liste_infos *infos = NULL;
    int join = rejoindre_enchere(sock_perso, addr_liaison, &infos, &id);
    if(join == -1) goto error;
    else{
        while(1){
            puts("En attente de nouveau pairs");
            struct sockaddr_in6 nouveau;
            socklen_t nouveau_len = sizeof(nouveau);

            if((recvfrom(sock_liaison, buffer, BUF_SIZE, 0, (struct sockaddr *) &nouveau, &nouveau_len)) < 0){
                perror("Erreur lors de la réception d'un message d'un nouveau pair dans la liaison");
                goto error;
            }

            if(compare_sockaddr_in6(&addr_perso, &nouveau)) continue;

            struct message *reponse = reseau_to_structure(buffer);
            if(reponse -> code == 3){
                if((nouveau_participant(sock_perso, id, addr_perso, nouveau)) == -1){
                    goto error;
                }
            }
        }
    }

    error:
        if(sock_perso != -1) close(sock_perso);
        if(sock_liaison != -1) close(sock_liaison);
        if(sock_enchere != -1) close(sock_enchere);
}   