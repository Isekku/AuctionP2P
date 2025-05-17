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

int connexion_vers_client_present(int *id, char* key, struct info *info_pair, struct sockaddr_in6 addr_perso, struct liste_infos **info_pair_perso);

int ajouts_nouveau_pair_dans_liste(struct liste_infos **infos, struct info *info_nouv_pair){
    if((add_suivant_liste_info(infos, info_nouv_pair)) == -1){
        fprintf(stderr,"Erreur lors de l'ajout de la paire dans la liste");
        return -1;
    }
    puts("Ajouts du nouveau pair !");
    return 1;
}

void print_adresse_2(struct sockaddr_in6 *addr){
    char ip_str[INET6_ADDRSTRLEN];

    if(inet_ntop(AF_INET6, &addr->sin6_addr, ip_str, sizeof(ip_str)) == NULL){
        perror("Erreur lors de l'utilisation de inet_ntop");
        return;
    }

    printf("Adresse IP : [%s], Port : %d\n", ip_str, ntohs(addr->sin6_port));
}

int reception_info(int sock, int *id, char *key, struct sockaddr_in6 addr_perso, struct liste_infos **infos){
    puts("Réception des infos des pairs");

    struct info *info = NULL;
    uint8_t mess_recv[BUFSIZE];

    if(recvfrom(sock, mess_recv, BUFSIZE, 0, NULL, NULL) < 0) goto error;
    struct message *reponse = reseau_to_structure(mess_recv);
    afficher_message(reponse);
    
    if(reponse->code == 4){
        info = reponse->message->rejoindre_enchere->info;
        return connexion_vers_client_present(id, key, info, addr_perso, infos);
    }
    else return 1; //TODO : Gérer le cas où je reçois un code indésirable


    error:
        return -1;
}

int verif_identifiant_unique(struct liste_infos *infos, int id){
    if(infos == NULL) return 1;
    else if(infos->info->id == id) return 0;
    else return verif_identifiant_unique(infos->suivant, id);
}

int creer_nouveau_identifiant(struct liste_infos *infos, int nouv_id){
    printf("Bon on commence par la pierre : %d\n", nouv_id);
    if(infos == NULL) return nouv_id+1;
    else if(infos->info->id > nouv_id) return creer_nouveau_identifiant(infos->suivant, infos->info->id);
    else return  creer_nouveau_identifiant(infos->suivant, nouv_id);
}

int envoi_information_vers_nouveau_pair(int sock_pair, struct rejoindre_enchere *reponse, struct liste_infos **infos, int *id, struct sockaddr_in6 addr_perso){
    if(reponse == NULL){
        fprintf(stderr, "Mauvais code pour l'utilisation de cette fonction ou message invalide\n");
        return -1;
    }
    puts("On m'a demandé d'envoyé des informations, donc je les envoies");

    uint8_t *message = NULL;
    size_t length;
    
    if(*id == reponse->info->id || verif_identifiant_unique(*infos, reponse->info->id) == 0){
        printf("L'id de base enft c'est %d\n", reponse->info->id);
        int newid = creer_nouveau_identifiant(*infos, reponse->info->id);
        printf("Le nouveau id sera : %d\n", newid);
        message = create_response_newid(&length, newid);
        reponse->info->id = newid;
    }
    else message = create_response_id(&length);

    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message réponse id");
        free(message);
        return -1;
    }

    if(send(sock_pair, message, length, 0) < 0){
        perror("Erreur lors de l'envoi du message de code 50 ou 51 au pair");
        free(message);
        return -1;
    }

    puts("Message envoyé concernant l'identifiant du nouveau pair !");

    struct liste_infos *temp = *infos;
    struct sockaddr_in6 addr_nouv_pair;
    addr_nouv_pair.sin6_family = AF_INET6;
    addr_nouv_pair.sin6_port = htons(reponse->info->port);
    addr_nouv_pair.sin6_addr = reponse->info->ip;
    
    free(message);
    message = NULL;

    message = create_info_message(&length, 6, reponse->info->id, (uint8_t *) reponse->info->cle, &addr_nouv_pair);
    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message réponse id");
        free(message);
        free(temp);
        return -1;
    }

    puts("Maintenant, je vais envoyé l'information de la nouvelle pair au autres");

    while(temp != NULL){
        if(temp->info->id == *id){
            temp = temp->suivant;
            continue;
        }
        int sock;

        struct sockaddr_in6 sock_addr = {0};
        sock_addr.sin6_family = AF_INET6;
        sock_addr.sin6_port = htons(temp->info->port);
        sock_addr.sin6_addr = temp->info->ip;

        if((sock = socket(PF_INET6, SOCK_STREAM, 0)) < 0){
            perror("Erreur lors de la création de la socket en mode TCP");
            free(message);
            free(temp);
            return -1;
        }

        if(connect(sock, (struct sockaddr *) &sock_addr, sizeof(sock_addr)) < 0){
            perror("Erreur lors de la connexion de la socket en mode TCP d'un pair déjà présent");
            close(sock);
            free(message);
            free(temp);
            return -1;
        }

        if(send(sock, message, length, 0) < 0){
            perror("Erreur lors de l'envoi du message au pair déjà existant");
            close(sock);
            free(message);
            free(temp);
            return -1;
        }

        printf("Message d'information du nouveau pair envoyé au pair avec id %d\n", temp->info->id);

        close(sock);
        temp = temp->suivant;
    }

    //TODO: FAIRE LA GESTION D'ENVOI D'INFORMATIONS DES AUTRES PAIRS
    puts("Maintenant, j'vais lui envoyer l'information des autres pairs");

    free(message);
    message = NULL;

    message = create_nb_mesage(&length, (uint16_t) *id, size_liste_infos(*infos), &addr_perso, *infos);
    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message code 7");
        free(message);
        close(sock_pair);
        free(temp);
        return -1;
    }

    puts("Voici le contenu du message :)");
    struct message *msg = reseau_to_structure(message);
    afficher_message(msg);

    if(send(sock_pair, message, length, 0) < 0){
        perror("Erreur lors de l'envoi du message de code 7");
        free(message);
        close(sock_pair);
        free(temp);
        return -1;
    }

    puts("J'ai fini d'envoyé mes messages. J'ajoute la pair dans ma liste");
    if(add_suivant_liste_info(infos, reponse->info) == -1){
        fprintf(stderr, "Erreur lors de l'ajout d'une nouvelle pair dans la liste");
        free(message);
        close(sock_pair);
        free(temp);
        return -1;
    }

    free(message);
    close(sock_pair);
    free(temp);
    return 1;
}

int connexion_vers_client_present(int *id, char* key, struct info *info_pair, struct sockaddr_in6 addr_perso, struct liste_infos **info_pairs_liste){
    puts("Je lui transmet mes informations et l'identifiant que j'aimerais avoir");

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

    printf("Socket en mode TCP (Ou TLS si mode sécurisé activé) créer\nMaintenant connexion avec : ");
    print_adresse_2(&addr_pair);

    if(connect(sock_tcp, (struct sockaddr *) &addr_pair, sizeof(addr_pair)) < 0){
        perror("Échec de la connexion TCP au pair Q");
        goto error;
    }

    puts("Connexion TCP établie avec Q.");

    if(send(sock_tcp, message, length, 0) != (ssize_t) length){
        perror("Erreur lors de l'envoi du message code 5");
        goto error;
    }

    puts("Message de code 5 envoyé avec succès. Maintenant en attente d'une réponse");


    if(recv(sock_tcp, buffer, sizeof(buffer), 0) <= 0){
        perror("Erreur ou fermeture de la connexion par Q");
        goto error;
    }

    reponse = reseau_to_structure(buffer);
    puts("Réception du message de Q : \n");
    afficher_message(reponse);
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

    puts("Maintenant, j'attends qu'il m'envoie les autres pairs...");
    memset(&buffer, 0, sizeof(buffer));
    if(recv(sock_tcp, buffer, BUFSIZE, 0) < 0){
        perror("Erreur lors de la réception du message de tous les pairs");
        free(message);
        free_message(reponse);
        close(sock_tcp);
    }

    reponse = reseau_to_structure(buffer);
    afficher_message(reponse);

    puts("Genre limite j'ai rien reçu");

    if(reponse == NULL){
        fprintf(stderr, "Erreur lors de la réception d'un message réseau\n");
        free(message);
        free_message(reponse);
        close(sock_tcp);
        return -1;
    }
    if(reponse->code == 7){
        *info_pairs_liste = reponse->message->rejoindre_enchere->info_pairs;
    }
    else{
        fprintf(stderr, "J'ai reçu un code non voulu ! : %d\n", reponse->code);
        free(message);
        free_message(reponse);
        close(sock_tcp);
        return -1;
    }

    free(message);
    free_message(reponse);
    close(sock_tcp);
    return 1;

    error:
        if(sock_tcp != -1) close(sock_tcp);
        if(message != NULL) free_message(reponse);
        free(message);
        return -1;
}

int rejoindre_enchere(int sock_perso, struct sockaddr_in6 addr_perso, struct sockaddr_in6 addr_liaison, struct liste_infos **infos, int *id){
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
                if((reception_info(sock_perso, id, "Les sanglots longs des violons de l'automnes blessent mon coeur d'une longueur monotone tout suffoquant blemme quand sonne l'heure je me souviens des jours anciens et je pleures :(", addr_perso, infos)) == -1) goto error;
                puts("C'est bon, j'ai reçu l'information de Q.\n");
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