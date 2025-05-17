#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <net/if.h>
#include "../include/messages.h"

#define KEY_SIZE 113

//FONCTION INTERNE
    int simple_code(uint8_t *buffer, uint8_t code, size_t *length) {
        if(!(code==3 || code==50)) {
            return -1;
        }
        buffer[0] = code;
        *length = 1;
        return 0;
    }

    int code_id_ip_port(uint8_t *buffer, uint16_t id, uint8_t code, size_t *length, const struct sockaddr_in6 *addr) {
        if(!(code==4 || code==5 || code==6 || code==7)) {
            return -1;
        }
        buffer[0] = code;
        
        uint16_t id_network = htons(id);
        memcpy(buffer + 1, &id_network, sizeof(uint16_t));
        memcpy(buffer + 3, &(addr->sin6_addr), sizeof(struct in6_addr));
        
        uint16_t port_network = addr->sin6_port;
        memcpy(buffer + 19, &port_network, sizeof(uint16_t));
        *length = 21;
        return 0;
    }

    int id_ip_port_cle(uint8_t *buffer, uint16_t id, struct in6_addr ip, uint16_t port, char *cle, size_t *length) {
        uint16_t id_network = htons(id);
        uint16_t port_network = htons(port);

        memcpy(buffer, &id_network, sizeof(uint16_t));
        memcpy(buffer + 2, &ip, sizeof(struct in6_addr));
        memcpy(buffer + 18, &port_network , sizeof(uint16_t));
        memcpy(buffer + 20, cle, KEY_SIZE);

        *length += 20 + KEY_SIZE;
        return 0;
    }

// Le message de demande de liaison un octet avec code 3
uint8_t* create_join_request(size_t *length) {
    uint8_t *buffer = malloc(1);  // Alloue juste l'espace nécessaire
    if (buffer == NULL) {
        return NULL;
    }
    if (simple_code(buffer, 3, length) < 0) {
        free(buffer);
        return NULL;
    }
    return buffer;
}

// La reponse si l'id est disponible code 50
uint8_t* create_response_id(size_t *length) {
    uint8_t *buffer = malloc(1);  // Alloue juste l'espace nécessaire
    if (buffer == NULL) {
        return NULL;
    }
    if (simple_code(buffer, 50, length) < 0) {
        free(buffer);
        return NULL;
    }
    return buffer;
}

uint8_t* create_response_newid(size_t *length,uint16_t id){
    uint8_t *buffer = malloc(3); //code + id
    if (buffer == NULL) {
        return NULL;
    }
    memset(buffer,0,3);
    buffer[0] = 51;
    uint16_t id_network = htons(id);
    memcpy(buffer + 1, &id_network, sizeof(uint16_t));
    *length = 3;
    return buffer;
}

uint8_t* create_join_response(size_t *length, uint16_t id, const struct sockaddr_in6 *addr) {
    uint8_t *buffer = malloc(21); // code 1 + ID 2 + IP 16 + PORT 2
    if(buffer == NULL) {
        return NULL;
    }
    
    memset(buffer, 0, 21);
    
    if (code_id_ip_port(buffer, id, 4, length, addr) < 0) {
        free(buffer);
        return NULL;
    }
    
    return buffer;
}

uint8_t* create_info_message(size_t *length, uint8_t code, uint16_t id, const uint8_t *key, const struct sockaddr_in6 *addr) {
    if(!(code==5 || code==6)) {
        perror("Mauvais code pour message info (5 ou 6)");
        return NULL;
    }
    
    uint8_t *buffer = malloc(21 + KEY_SIZE); // 21 octets + taille de la clé
    if(buffer == NULL) {
        return NULL;
    }
  
    memset(buffer, 0, 21 + KEY_SIZE);
    
    if (code_id_ip_port(buffer, id, code, length, addr) < 0) {
        free(buffer);
        return NULL;
    }
    
    memcpy(buffer + 21, key, KEY_SIZE);
    *length += KEY_SIZE;
    
    return buffer;
}

int add_info_to_buffer(uint8_t *buffer, struct liste_infos *infos){
    size_t size = 0;
    struct liste_infos *temp = infos;
    while(temp != NULL){
        id_ip_port_cle(buffer + size, temp->info->id, temp->info->ip, temp->info->port, temp->info->cle, &size);
        temp = temp->suivant;
    }
    puts("Info des pairs mis à la fin du buffer !");
    return size;
}

uint8_t* create_nb_mesage(size_t *length, uint16_t id, uint16_t nb, struct sockaddr_in6 *addr, struct liste_infos *infos){
    uint8_t *buffer = malloc(23 + (nb * (20 + KEY_SIZE)));
    if(buffer == NULL) {
        return NULL;
    }

    memset(buffer, 0, 23 + nb * (20 + KEY_SIZE));

    if (code_id_ip_port(buffer, id,7, length, addr) < 0) {
        free(buffer);
        return NULL;
    }
    uint16_t network_nb = htons(nb);

    memcpy(buffer+21,&network_nb,2);
    *length+=2;
    *length += add_info_to_buffer(buffer+23, infos);

    return buffer;
}  

uint8_t* create_selling_message(size_t *length,uint16_t code,uint16_t id,uint32_t numv, uint32_t prix){
    
    if(!(code==8 || code==9 || code==10 || code==11 || code==12 || code ==14 ||code==15)){
        return NULL;
    }

    uint8_t *buffer = malloc(11);// code 1 + id 2 + numv 4 + prix 4
    if(buffer == NULL) {
        return NULL;
    }

    memset(buffer, 0, 11);

    buffer[0] = code;
    
    uint16_t id_network = htons(id);
    memcpy(buffer+1,&id_network,2);

    uint32_t numv_network = htonl(numv);
    memcpy(buffer+3,&numv_network,4);

    uint32_t prix_network = htonl(prix);
    memcpy(buffer+7,&prix_network,4);

    *length = 11;
    
    return buffer;
}

uint8_t* create_quit(size_t *length,uint16_t id){
    uint8_t *buffer = malloc(3); //code + id
    if (buffer == NULL) {
        return NULL;
    }
    memset(buffer,0,3);
    buffer[0] = 13;
    uint16_t id_network = htons(id);
    memcpy(buffer + 1, &id_network, sizeof(uint16_t));
    *length = 3;
    return buffer;
}

// Message d'annulation de vente et de disparition du superviseur (code 16 ou 17)
uint8_t* create_supervisor_disappearance(size_t *length, uint16_t id, uint32_t numv, uint8_t code) {
    if(!(code==16 || code==17)){
        return NULL;
    }

    uint8_t *buffer = malloc(7); // code 1 + id 2 + numv 4
    if(buffer == NULL) {
        return NULL;
    }
    
    buffer[0] = code;
    
    uint16_t id_network = htons(id);
    memcpy(buffer + 1, &id_network, sizeof(uint16_t));
    
    uint32_t numv_network = htonl(numv);
    memcpy(buffer + 3, &numv_network, sizeof(uint32_t));
    
    *length = 7;
    
    return buffer;
}

// Message pour retirer des pairs disparus (code 18)
uint8_t* create_peers_disappearance(size_t *length, uint16_t id, uint16_t nb) {
    uint8_t *buffer = malloc(5); // code 1 + id 2 + nb 2
    if(buffer == NULL) {
        return NULL;
    }
    
    buffer[0] = 18;
    
    uint16_t id_network = htons(id);
    memcpy(buffer + 1, &id_network, sizeof(uint16_t));
    
    uint16_t network_nb = htons(nb);

    memcpy(buffer+3,&network_nb,2);
    
    *length = 5;
    
    return buffer;
}

// Message code 1 envoyé par un pair P au superviseur Q
uint8_t* create_consensus_peer_message(size_t *length, uint16_t id, const uint8_t *mess, uint8_t lmess) {
    //Version sans sécurité, LSIG = 0 et SIG est absent
    uint8_t lsig = 0;
    uint8_t *buffer = malloc(5 + lmess + lsig); // code 1 + id 2 + lmess 1 + mess lmess + lsig 1 + sig lsig
    if(buffer == NULL) {
        return NULL;
    }
    
    buffer[0] = 1; 
    
    uint16_t id_network = htons(id);
    memcpy(buffer + 1, &id_network, sizeof(uint16_t));
    
    memcpy(buffer + 3, &lmess, sizeof(uint8_t));
    
    memcpy(buffer + 4, mess, lmess);

    buffer[4 + lmess] = lsig; //Position de lsig
    
    *length = 4 + lmess;
    
    return buffer;
}

// Message code 2 envoyé par le superviseur Q aux pairs
uint8_t* create_consensus_supervisor_message(size_t *length, uint16_t id, const uint8_t *mess, uint8_t lmess, uint16_t nb) {
    //Version sans sécurité, LSIG = 0 et SIG est absent
    uint8_t lsig = 0;
    uint8_t *buffer = malloc(7 + lmess); // code 1 + id 2 + lmess 1 + mess lmess + lsig 1 + sig lsig + nb 2
    if(buffer == NULL) {
        return NULL;
    }
    
    buffer[0] = 2; // CODE = 2
    
    uint16_t id_network = htons(id);
    memcpy(buffer + 1, &id_network, sizeof(uint16_t));
    
    memcpy(buffer + 3, &lmess, sizeof(uint8_t));
    
    memcpy(buffer + 4, mess, lmess);

    buffer[4 + lmess] = lsig; //Position de lsig
    
    uint16_t network_nb = htons(nb);
    memcpy(buffer + 5 + lmess + lsig, &network_nb, sizeof(uint16_t));
    
    *length = 7 + lmess + lsig;
    
    return buffer;
}
