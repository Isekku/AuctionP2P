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

#include "../../include/messages.h"
#include "../../include/structures/structures-affichage.h"
#include "../../include/structures/structures-fonctions.h"
#include "../../include/structures/structures-message.h"

void print_adresse_2(struct sockaddr_in6 *addr){
    char ip_str[INET6_ADDRSTRLEN];

    if(inet_ntop(AF_INET6, &addr->sin6_addr, ip_str, sizeof(ip_str)) == NULL){
        perror("Erreur lors de l'utilisation de inet_ntop");
        return;
    }

    printf("Adresse IP : [%s], Port : %d\n", ip_str, ntohs(addr->sin6_port));
}

struct info *copie_info(struct info *src) {
    if (!src) return NULL;

    struct info *copy = malloc(sizeof(struct info));
    if (!copy) return NULL;

    copy->id = src->id;
    copy->port = src->port;
    memcpy(copy->cle, src->cle, sizeof(src->cle));
    copy->ip = src->ip;
    
    return copy;
}

int verif_identifiant_unique(struct liste_infos *infos, int id){
    if(infos == NULL) return 1;
    else if(infos->info->id == id) return 0;
    else return verif_identifiant_unique(infos->suivant, id);
}

int creer_nouveau_identifiant(struct liste_infos *infos, int nouv_id){
    if(infos == NULL) return nouv_id+1;
    else if(infos->info->id > nouv_id) return creer_nouveau_identifiant(infos->suivant, infos->info->id);
    else return  creer_nouveau_identifiant(infos->suivant, nouv_id);
}

int ajouts_nouveau_pair_dans_liste(struct liste_infos **infos, struct info *info_nouv_pair){
    if((add_suivant_liste_infos(infos, info_nouv_pair)) == -1){
        fprintf(stderr,"Erreur lors de l'ajout de la paire dans la liste");
        return -1;
    }
    puts("Ajouts du nouveau pair !");
    return 1;
}

int nouveau_participant(int sock_perso, int id, struct sockaddr_in6 addr_perso, struct sockaddr_in6 nouveau){
    puts("Un nouveau participant à été détecté ! Il s'agit de : ");
    print_adresse_2(&nouveau);
    
    size_t length;
    uint8_t *mess = create_join_response(&length, id, &addr_perso);
    
    //Envoie des message avec informations personnelles
    if((sendto(sock_perso, mess, length, 0,(struct sockaddr *) &nouveau, sizeof(nouveau))) < 0){
        perror("Erreur lors de l'envoi des informations au nouveau pair");
        goto error;
    }

    free(mess);
    return 1;

    error:
        free(mess);
        return -1;
}


int envoi_information_vers_nouveau_pair(int sock_pair, struct rejoindre_enchere *reponse, struct liste_infos **infos, int *id, struct sockaddr_in6 addr_enchere){
    if(reponse == NULL){
        fprintf(stderr, "Mauvais code pour l'utilisation de cette fonction ou message invalide\n");
        return -1;
    }

    uint8_t *message = NULL;
    size_t length;
    
    if(*id == reponse->info->id || verif_identifiant_unique(*infos, reponse->info->id) == 0){
        int newid = creer_nouveau_identifiant(*infos, reponse->info->id);
        message = create_response_newid(&length, newid);
        reponse->info->id = newid;
    }
    else message = create_response_id(&length);

    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message réponse id");
        goto error;
    }

    if(send(sock_pair, message, length, 0) < 0){
        perror("Erreur lors de l'envoi du message de code 50 ou 51 au pair");
        goto error;
    }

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
        goto error;
    }

    //Envoie de l'informations du nouveau pair au pairs déjà présent.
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
            goto error;
        }

        if(connect(sock, (struct sockaddr *) &sock_addr, sizeof(sock_addr)) < 0){
            perror("Erreur lors de la connexion de la socket en mode TCP d'un pair déjà présent");
            close(sock);
            goto error;
        }

        if(send(sock, message, length, 0) < 0){
            perror("Erreur lors de l'envoi du message au pair déjà existant");
            close(sock);
            goto error;
        }

        printf("Message d'information du nouveau pair envoyé au pair avec id %d\n", temp->info->id);

        close(sock);
        temp = temp->suivant;
    }

    //Envoie au nouveau pair les informations des autres pairs.
    free(message);
    message = create_nb_message(&length, (uint16_t) *id, size_liste_infos(*infos), &addr_enchere, *infos);

    if(message == NULL){
        fprintf(stderr, "Erreur lors de la création du message code 7");
        goto error;
    }

    if(send(sock_pair, message, length, 0) < 0){
        perror("Erreur lors de l'envoi du message de code 7");
        goto error;
    }

    //Ajouts du nouveau pair dans ma liste.
    if(add_suivant_liste_infos(infos, copie_info(reponse->info)) == -1){
        fprintf(stderr, "Erreur lors de l'ajout d'une nouvelle pair dans la liste");
        goto error;
    }

    free(message);

    char buf[3];
    if(recv(sock_pair, buf, 3 ,0) < 0){
        perror("Erreur lors de la lecture du message de confirmation de tous les messages par le pair P");
        goto error;
    }
    close(sock_pair);
    return 1;

    error:
        if(message != NULL) free(message);
        close(sock_pair);
        return -1;
}