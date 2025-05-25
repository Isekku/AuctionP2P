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
#include <signal.h>
#include <ctype.h>

#include "../include/messages.h"

#include "../include/rejoindre-enchere/nouveau-pair.h"
#include "../include/rejoindre-enchere/pair-deja-present.h"

#include "../include/suppression-enchere/pair-encore-present.h"
#include "../include/suppression-enchere/pair-quittant.h"

#include "../include/finalisation-enchere/superviseur-warning.h"

#include "../include/deroulement-enchere/participant-enchere.h"
#include "../include/deroulement-enchere/superviseur-enchere.h"

#include "../include/structures/structures-affichage.h"
#include "../include/structures/structures-fonctions.h"
#include "../include/structures/structures-message.h"

#define BUFSIZE 1024 


struct argument {
    char *nom_commande;
    uint32_t argument1;
    uint32_t argument2;
};

int is_int(const char *str) {
    if (str == NULL || *str == '\0') {
        return 0;
    }

    const char *p = str;
    while (*p) {
        if (!isdigit((unsigned char)*p)) {
            return 0;
        }
        p++;
    }

    return 1;
}

struct argument *buffer_to_struct_argument(char *buffer){
    struct argument *reponse = NULL;
    char *nom_commande = NULL;

    if ((reponse = malloc(sizeof(struct argument))) == NULL) {
        perror("Erreur lors de l'allocation mémoire de la structure argument");
        return NULL;
    }

    // Supprimer les espaces en tête
    while (isspace((unsigned char)*buffer)) buffer++;

    // Chercher le ':'
    char *sep = strchr(buffer, ':');
    if (!sep) goto error;

    // Extraire nom_commande (partie avant ':')
    int len_cmd = sep - buffer;
    while (len_cmd > 0 && isspace((unsigned char)buffer[len_cmd - 1])) len_cmd--; // supprimer espace avant ':'

    if ((nom_commande = malloc(len_cmd + 1)) == NULL) {
        perror("Erreur alloc commande");
        goto error;
    }
    strncpy(nom_commande, buffer, len_cmd);
    nom_commande[len_cmd] = '\0';
    reponse->nom_commande = nom_commande;

    // Partie après ':' (ignorer espaces initiaux)
    char *args = sep + 1;
    while (isspace((unsigned char)*args)) args++;

    if (strcmp(nom_commande, "init") == 0) {
        if (!is_int(args)) goto error;
        reponse->argument1 = atoi(args);
        reponse->argument2 = 0;
    }
    else if (strcmp(nom_commande, "proposition") == 0) {
        // Nettoyer et extraire arg1 puis arg2
        char *semi = strchr(args, ';');
        if (!semi) goto error;

        // arg1
        int len1 = semi - args;
        while (len1 > 0 && isspace((unsigned char)args[len1 - 1])) len1--;
        char temp1[32] = {0};
        strncpy(temp1, args, len1);
        if (!is_int(temp1)) goto error;
        reponse->argument1 = atoi(temp1);

        // arg2
        char *a2 = semi + 1;
        while (isspace((unsigned char)*a2)) a2++;
        if (!is_int(a2)) goto error;
        reponse->argument2 = atoi(a2);

    }
    else if (strcmp(nom_commande, "quit") == 0) {
        reponse->argument1 = 0;
        reponse->argument2 = 0;
    }
    else {
        goto error;
    }

    return reponse;

error:
    if (nom_commande) free(nom_commande);
    if (reponse) free(reponse);
    return NULL;
}


int gestion_commande_terminal(char *buffer, int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, uint32_t *numvSupervise, int *isSuperviseur, int *cpt, struct liste_encheres **encheres_actifs, struct timeval **delai,struct liste_infos *infos){
    struct argument *commande = buffer_to_struct_argument(buffer);
    if(commande == NULL) goto error;
    
    int result = 1;  // Par défaut, succès

    if(strcmp(commande->nom_commande, "quit") == 0){
        if(*isSuperviseur == 1){
            fprintf(stderr, "Vous ne pouvez pas quitter l'enchère tant que vous en supervisé une\n");
        }
        else{
            envoi_desistement_enchere(sock_perso_udp, addr_enchere, id,infos);
            result = 2;  // Code spécial pour quit
        }
    }
    else if(strcmp(commande->nom_commande, "init") == 0){
        if(*isSuperviseur){
            fprintf(stderr, "Vous ne pouvez pas initier une nouvelle vente car vous supervisez déjà une\n");
        }
        else{
            initier_vente(sock_perso_udp, addr_enchere, id, *cpt, commande->argument1, encheres_actifs, numvSupervise, isSuperviseur, infos);
            *cpt = *cpt + 1;

            *delai = malloc(sizeof(struct timeval));
            if(*delai == NULL) {
                result = -1;
                goto cleanup;
            }
            memset(*delai, 0, sizeof(struct timeval));
            (*delai)->tv_sec = 30;
            (*delai)->tv_usec = 0;
            puts("J'ai bien initialisé le délai entre les ventes");
        }
    }
    else{
        envoi_proposition(sock_perso_udp, addr_enchere, id, commande->argument1, commande->argument2,infos);
    }

cleanup:
    // TOUJOURS libérer commande
    if(commande != NULL) {
        if(commande->nom_commande != NULL) free(commande->nom_commande);
        free(commande);
    }
    return result;

error:
    if(commande != NULL) {
        if(commande->nom_commande != NULL) free(commande->nom_commande);
        free(commande);
    }
    return -1;
}