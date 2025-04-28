#include "include/messages.h"
#include "include/structures/structures-affichage.h"
#include "include/structures/structures-fonctions.h"
#include "include/structures/structures-message.h"
#include <stdio.h>

int main(int argc, char const *argv[]){
    size_t length = 0;
    struct sockaddr_in6 sa6 = {
        .sin6_family = AF_INET6,                             // Famille IPv6
        .sin6_port = htons(12345),                           // Port 12345
        .sin6_scope_id = 0,                                  // Scope ID (0 dans ce cas)
    };

    // Valeur fictive d'adresse IPv6 : '2001:0db8:85a3::7334'
    inet_pton(AF_INET6, "2001:0db8:85a3:0000:0000:8a2e:0370:7334", &(sa6.sin6_addr));

    uint8_t *buffer = create_response_newid(&length, 1702);
    struct message *res = reseau_to_structure(buffer);

    afficher_message(res);
}