#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <net/if.h>
#include <signal.h>

// Inclure vos headers (chemins depuis test/)
#include "../include/messages.h"
#include "../include/structures/structures-fonctions.h"
#include "../include/structures/structures-message.h"
#include "../include/gestion_code.h"
#include "../include/consensus/superviseur.h"
#include "../include/consensus/supervise.h"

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
 * Fonction permettant la création d'une socket avec une ip (optionnel), un port et une adresse multicast (optionnel) fourni en argument.
 * @param ip Une adresse ip (optionnel) fourni en chaîne de caractère ou rien si on préfère in6addr_any.
 * @param port Port voulu pour la socket.
 * @param isMulticast Un entier permettant de savoir si la socket représente une adresse multicast.
 * @param current_addr Pointeur vers où sera stocké la structure sockaddr_in6 créer par la fonction si non null
 * @param isTCP Un entier permettant de savoir si la socket doit être en mode TCP ou non
 * @param interface L'interface utilisé
 * @return -1 si le processus s'est mal passé ou la socket sinon.
 */
int create_socket(char *ip, uint16_t port, int isMulticast, struct sockaddr_in6 *current_addr, int isTCP, char *interface){
    int sock;

    if(!isTCP){
        if((sock = socket(PF_INET6, SOCK_DGRAM, 0)) < 0){
            perror("Erreur lors de la création de la socket en UDP");
            return -1;
        }
    }
    else{
        if((sock = socket(PF_INET6, SOCK_STREAM, 0)) < 0){
            perror("Erreur lors de la création de la socket en TCP");
            return -1;
        }
    }

    struct sockaddr_in6 addr = {0};
    memset(&addr, 0, sizeof(addr));
    addr.sin6_family = AF_INET6;
    addr.sin6_port = htons(port);

    if(ip == NULL || isMulticast) addr.sin6_addr = in6addr_any;
    else {
        if(inet_pton(AF_INET6, ip, &addr.sin6_addr) == 0){
            fprintf(stderr, "Adresse IP (%s) invalides.\n", ip);
            goto error;
        }
        addr.sin6_scope_id = if_nametoindex(interface);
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

    if(isTCP){
        if(listen(sock, 0) < 0){
            perror("Erreur lors du listen en mode TCP (ou sécurisé)");
            goto error;
        }
    }

    if(current_addr != NULL) *current_addr = addr;

    if(isMulticast){
        inet_pton(AF_INET6, ip, &current_addr->sin6_addr);
        if(ip == NULL){
            fprintf(stderr, "L'IP ne doit pas être nul");
            goto error;
        }

        struct ipv6_mreq mreq;
        if(inet_pton(AF_INET6, ip, &mreq.ipv6mr_multiaddr) == 0){
            fprintf(stderr, "Adresse IP (%s) invalide.\n", ip);
            goto error;
        }
        mreq.ipv6mr_interface = if_nametoindex(interface);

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
        fprintf(stderr, "Usage: %s <adresse_personnelle> <port_personnel> <addresse_liaison> <port_liaison> <id_souhaité> <interface>", argv[0]);
        return EXIT_FAILURE;
    }

    int id = atoi(argv[5]);
    printf("Voici l'id que je veux : %d\n", id);

    int sock_perso_udp = -1;
    int sock_perso_tcp = -1;
    struct sockaddr_in6 addr_perso = {0};

    int sock_liaison = -1;
    struct sockaddr_in6 addr_liaison = {0};

    int sock_enchere = -1;
    struct sockaddr_in6 addr_enchere = {0};

    char *interface = argv[6];

    struct liste_infos *info_pairs = NULL;

    if((sock_perso_udp = create_socket(argv[1], atoi(argv[2]), 0, &addr_perso, 0, interface)) == -1) goto error;
    printf("Socket perso udp (%d) avec adresse : ", sock_perso_udp);
    print_adresse(&addr_perso);
    if((sock_perso_tcp = create_socket(argv[1], atoi(argv[2]), 0, &addr_perso, 1, interface)) == -1) goto error;
    printf("Socket perso tcp (%d) avec adresse : ", sock_perso_tcp);
    print_adresse(&addr_perso);

    if((sock_liaison = create_socket(argv[3], atoi(argv[4]), 1, &addr_liaison, 0, interface)) == -1) goto error;
    printf("Socket liaison (%d) avec adresse : ", sock_liaison);
    print_adresse(&addr_liaison);
    
    if((sock_enchere = create_socket("ff16::1", 7002, 1, &addr_enchere, 0, interface)) == -1) goto error;
    printf("Socket enchere (%d) avec adresse : ", sock_enchere);
    print_adresse(&addr_enchere);

// Créer un message peers_disappearance au lieu de consensus_peer_message
    size_t length;
    uint16_t nb_pairs_disparus = 6; // Valeur arbitraire comme demandé
    uint8_t *disappearance_msg = create_peers_disappearance(&length, id, nb_pairs_disparus);

    if(disappearance_msg != NULL) {
        printf("Message peers_disappearance créé: %zu octets (id=%d, nb=%d)\n", length, id, nb_pairs_disparus);
        
        // Afficher le contenu du message pour debug
        printf("Contenu du message: ");
        for(size_t i = 0; i < length; i++) {
            printf("%02x ", disappearance_msg[i]);
        }
        printf("\n");
        

        printf("Taille du message: %zu octets\n", length);
        // Multidiffusion du message
        if(sendto(sock_perso_udp, disappearance_msg, length, 0, (struct sockaddr*)&addr_liaison, sizeof(addr_liaison)) >= 0) {
            printf("Message peers_disappearance envoyé avec succès\n");
            
            // Appel de la fonction consensus_superviseur avec le nouveau message

            printf("Socket udp avant : %d\n",sock_perso_udp);
            print_adresse(&addr_perso);
            consensus_superviseur(id, sock_perso_udp, "Sekou", &addr_enchere, disappearance_msg, length);
        } else {
            perror("Erreur multidiffusion");
        }
        
        free(disappearance_msg);
    } else {
        printf("Erreur création message peers_disappearance\n");
    }
    

    return 1;

    error:
        if(sock_perso_udp != -1) close(sock_perso_udp);
        if(sock_perso_tcp != -1) close(sock_perso_tcp);
        if(sock_liaison != -1) close(sock_liaison);
        if(sock_enchere != -1) close(sock_enchere);
}   
