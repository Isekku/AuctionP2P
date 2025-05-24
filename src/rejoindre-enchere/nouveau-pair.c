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

#include "../../include/messages.h"
#include "../../include/structures/structures-affichage.h"
#include "../../include/structures/structures-fonctions.h"
#include "../../include/structures/structures-message.h"

#define BUFSIZE 1024

#define START_PORT 7003
#define MAX_PORT 7100

/**
 * Fonction permettant de créer une socket (qui représentera la socket enchère) en activant l'abonnement au multicast.
 * @param sock_enchere Adresse d'où sera stocké la socket abonné au groupe multicast d'enchère.
 * @param addr_enchere Adresse d'une structure sockaddr_in6 où sera stocké l'adresse IP et le port de l'adresse enchère.
 * @param interface L'interface utilisé.
 * @return -1 en cas d'erreurs. 1 sinon.
 */
int create_socket_enchere(int *sock_enchere,struct sockaddr_in6 *addr_enchere, char *interface){
    if((*sock_enchere = socket(PF_INET6, SOCK_DGRAM, 0)) < 0){
        perror("Erreur lors de la création de la socket en TCP");
        return -1;
    }

    int optval = 1;
    int port = START_PORT;

    struct sockaddr_in6 addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin6_family = AF_INET6;
    inet_pton(AF_INET6, "ff16::1", &addr.sin6_addr);

    if (setsockopt(*sock_enchere, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
        perror("Erreur lors de setsockopt SO_REUSEADDR");
        goto error;
    }

    #ifdef SO_REUSEPORT
    if (setsockopt(*sock_enchere, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval)) < 0) {
        perror("Erreur lors de setsockopt SO_REUSEPORT");
        goto error;
    }
    #endif

    while(port < MAX_PORT){
        addr.sin6_port = htons(port);
        if(bind(*sock_enchere, (struct sockaddr *) &addr, sizeof(addr)) == 0) break;
        port++;
        if(port == MAX_PORT + 1) goto error;
    }

    struct ipv6_mreq mreq;
    if(inet_pton(AF_INET6, "ff16::1", &mreq.ipv6mr_multiaddr) == 0){
        fprintf(stderr, "Adresse IP (%s) invalide.\n", "ff16::1");
        goto error;
    }
    mreq.ipv6mr_interface = if_nametoindex(interface);

    if(setsockopt(*sock_enchere, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq, sizeof(mreq)) < 0){
        perror("Erreur lors de l'abonnement à la socket au groupe multicast");
        goto error;
    }

    *addr_enchere = addr;
    printf("Socket enchère (%d) avec adresse : Adresse IP : [ff16::1], Port : %d\n", *sock_enchere, port);

    return 1;
    
    error:
        return -1;
}

int copy_list(struct liste_infos **dest, struct liste_infos *src) {
    *dest = NULL;
    struct liste_infos **current = dest;

    while (src != NULL) {
        struct liste_infos *new_node = malloc(sizeof(struct liste_infos));
        if (!new_node) {
            perror("malloc");
            // Libérer la liste déjà créée
            while (*dest) {
                struct liste_infos *tmp = *dest;
                *dest = (*dest)->suivant;
                free(tmp);
            }
            return -1;
        }
        new_node->info = src->info; // copie struct info brut
        new_node->suivant = NULL;
        *current = new_node;
        current = &new_node->suivant;
        src = src->suivant;
    }
    return 0;
}


int connexion_vers_client_present(int *id, char* key, struct info *info_pair, struct sockaddr_in6 addr_perso, struct liste_infos **info_pairs_liste, int *sock_enchere, struct sockaddr_in6 *addr_enchere, char *interface){
    
    //Je lui transmet mes informations et l'identifiant que j'aimerais avoir
    int sock_tcp = -1;
    struct sockaddr_in6 addr_pair = {0};
    size_t length;
    uint8_t buffer[BUFSIZE];
    struct message *reponse = NULL;

    uint8_t *message = create_info_message(&length, 5, *id, (uint8_t *) key, &addr_perso);
    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message d'information avec code 5\n");
        goto error;
    }
    
    addr_pair.sin6_family = AF_INET6;
    addr_pair.sin6_port = htons(info_pair->port);
    addr_pair.sin6_addr = info_pair->ip;

    if((sock_tcp = socket(PF_INET6, SOCK_STREAM, 0)) < 0){
        perror("Erreur lors de la création de la socket perso en mode TCP");
        goto error;
    }

    //Socket en mode TCP (Ou TLS si mode sécurisé activé) créée.
    if(connect(sock_tcp, (struct sockaddr *) &addr_pair, sizeof(addr_pair)) < 0){
        perror("Échec de la connexion TCP au pair Q");
        goto error;
    }

    //Connexion TCP établie avec Q.
    if(send(sock_tcp, message, length, 0) != (ssize_t) length){
        perror("Erreur lors de l'envoi du message code 5");
        goto error;
    }

    //Message de code 5 envoyé avec succès. Maintenant en attente d'une réponse
    if(recv(sock_tcp, buffer, sizeof(buffer), 0) <= 0){
        perror("Erreur ou fermeture de la connexion par Q");
        goto error;
    }

    reponse = reseau_to_structure(buffer);

    //Réception du message de Q
    if(reponse->code == 50){
        puts("Identifiant accepté par Q.");
    }
    else if(reponse->code == 51){
        printf("Identifiant refusé par Q. Donc attribution d'un nouvel identifiant : %d\n", reponse->message->rejoindre_enchere->info->id);
        *id = reponse->message->rejoindre_enchere->info->id;
    }
    else{
        fprintf(stderr, "Code de message innatendu : %d\n", reponse->code);
        goto error;
    }

    free_message(reponse);
    reponse = NULL;
    //En attente de la réception des autres pairs.
    memset(&buffer, 0, sizeof(buffer));
    int nb;
    if((nb = recv(sock_tcp, buffer, BUFSIZE, 0)) < 0){
        perror("Erreur lors de la réception du message de tous les pairs");
        goto error;
    }

    reponse = reseau_to_structure(buffer);
    
    if(reponse == NULL){
        fprintf(stderr, "Erreur lors de la réception d'un message réseau\n");
        goto error;
    }
    else if(reponse->code == 7){
        if(copy_list(info_pairs_liste, reponse->message->rejoindre_enchere->info_pairs) == -1){
            fprintf(stderr, "Erreur lors de la copie de la liste des pairs\n");
            goto error;
        }

        struct sockaddr_in6 addr = {0};
        addr.sin6_family = AF_INET6;
        addr.sin6_port = ntohs(reponse->message->rejoindre_enchere->info->port);
        addr.sin6_addr = in6addr_any;

        if((*sock_enchere = socket(AF_INET6, SOCK_DGRAM, 0)) < 0){
            perror("Erreur lors de la création de la socket enchère");
            goto error;
        }

        int optval = 1;
        if(setsockopt(*sock_enchere, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0){
            perror("setsockopt SO_REUSEADDR");
            goto error;
        }
        #ifdef SO_REUSEPORT
        if(setsockopt(*sock_enchere, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval)) < 0){
            perror("setsockopt SO_REUSEPORT");
            goto error;
        }
        #endif

        if((bind(*sock_enchere, (struct sockaddr *) &addr, sizeof(addr))) < 0){
            perror("Erreur lors du bind de la socket enchère");
            goto error;
        }

        struct ipv6_mreq mreq;
        inet_pton(AF_INET6, "ff16::1", &mreq.ipv6mr_multiaddr);
        mreq.ipv6mr_interface = if_nametoindex(interface);

        if (setsockopt(*sock_enchere, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq, sizeof(mreq)) < 0) {
            perror("Erreur lors de l'adhésion au groupe multicast de l'enchère");
            goto error;
        }

        addr.sin6_addr = reponse->message->rejoindre_enchere->info->ip;
        *addr_enchere = addr;

        printf("Socket enchère (%d) avec adresse : Adresse IP : [ff16::1], Port : %d\n", *sock_enchere, ntohs(addr_enchere->sin6_port));
    }
    else{
        fprintf(stderr, "J'ai reçu un code non voulu ! : %d\n", reponse->code);
        goto error;
    }

    free(message);
    send(sock_tcp, "ACK", 3, 0);
    close(sock_tcp);
    afficher_message(reponse);
    free_message(reponse);
    return 1;

    error:
        if(sock_tcp != -1) close(sock_tcp);
        if(message != NULL) free(message);
        if(reponse != NULL) free_message(reponse);
        return -1;
}

int reception_info(int sock, int *id, char *key, struct sockaddr_in6 addr_perso, struct liste_infos **infos, int *sock_enchere, struct sockaddr_in6 *addr_enchere, char *interface){
    //Réception des infos des pairs

    struct info *info = NULL;
    struct message *reponse = NULL;
    uint8_t mess_recv[BUFSIZE];

    //Sélectionne qu'une seule pairs
    if(recvfrom(sock, mess_recv, BUFSIZE, 0, NULL, NULL) < 0) goto error;
    reponse = reseau_to_structure(mess_recv);

    if(reponse->code == 4){
        info = reponse->message->rejoindre_enchere->info;
        if(connexion_vers_client_present(id, key, info, addr_perso, infos, sock_enchere, addr_enchere, interface) == -1) goto error;
    }
    else goto error;

    free_message(reponse);
    return 1;

    error:
        if(reponse != NULL) free_message(reponse);
        return -1;
}

int rejoindre_enchere(int sock_perso, struct sockaddr_in6 addr_perso, struct sockaddr_in6 addr_liaison, struct liste_infos **infos, int *id, int *sock_enchere, struct sockaddr_in6 *addr_enchere, char *interface){
    size_t length;
    uint8_t *mess = create_join_request(&length);
    
    //Envoie une demande pour rejoindre l'enchère (message de code 3)
    if(sendto(sock_perso, mess, length, 0, (struct sockaddr *) &addr_liaison, sizeof(addr_liaison)) < 0){
        perror("Erreur lors de l'envoi du message");
        goto error;
    }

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
                if((reception_info(sock_perso, id, "Les sanglots longs des violons de l'automnes blessent mon coeur d'une longueur monotone tout suffoquant blemme quand sonne l'heure je me souviens des jours anciens et je pleures :(", addr_perso, infos, sock_enchere, addr_enchere, interface)) == -1) goto error;
                free(mess);
                return 1;
            }
        }
    }

    printf("Pas de système d'enchère mis en place, donc mise en place d'un nouveau\n");

    //Créations d'un système d'enchères
    if(create_socket_enchere(sock_enchere, addr_enchere, interface) == -1) goto error;

    free(mess);
    return 2;

    error:
        free(mess);
        return -1;
}