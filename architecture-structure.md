
# Architecture du Code - Structures et Message

Ce document explique la structure du code et quand utiliser chaque structure en fonction du code de message reçu. Chaque structure est liée à un code spécifique, ce qui détermine les données que nous devons extraire du message réseau.

## Structures de Messages

Le message est envoyé sous forme d’un tableau de bytes (buffer), et la première étape consiste à déterminer quel type de message il s'agit en fonction du **code** (le premier octet du message). En fonction de ce code, on extrait différentes informations du buffer et on remplit une structure spécifique. Voici les structures utilisées et quand les utiliser.

---

### **1. Structure `consensus` (Code 1 et 2)**

- **Code**: `1` ou `2`
- **Description**: Utilisée pour représenter un message de type "consensus", qui contient des informations sur un ID et une signature. Dans le cas du code 2, des paires supplémentaires peuvent être présentes.
- **Champs**:
  - `pair`: Contient l'ID et la signature.
  - `mess`: Un message associé au consensus.
  - `liste_pairs`: Liste de paires `(id, sig)` supplémentaires si le code est 2.
  
- **Usage**:
  - **Code 1**: Le message contient juste un `ID`, un `message`, et une signature.
  - **Code 2**: En plus des champs du code 1, ce message contient une liste de paires d'ID et de signatures supplémentaires.

---

### **2. Structure `rejoindre_enchere` (Code 4, 5, 6, 7, 51)**

- **Code**: `4`, `5`, `6`, `7`, ou `51`
- **Description**: Cette structure est utilisée pour gérer les messages de type "rejoindre une enchère". Elle contient les informations d'un pair qui rejoint l'enchère, ainsi que d'autres informations sur les pairs.
- **Champs**:
  - `info`: Contient les informations de l'enchère (ID, IP, port, clé).
  - `info_pairs`: Liste des autres informations de pairs si le code le demande (code 7).

- **Usage**:
  - **Code 5 et 6**: Le message contient un ID, une IP, un port, et une clé.
  - **Code 7**: En plus de l'ID, de l'IP, du port, et de la clé, il y a une liste d'informations de pairs.

---

### **3. Structure `enchere` (Code 8 à 18)**

- **Code**: `8` à `18`
- **Description**: Représente un message de type enchère. Cela inclut des informations sur l'ID de l'enchère, le numéro de l'enchère, le prix, et éventuellement des paires d'IDs supplémentaires.
- **Champs**:
  - `id`: ID de l'enchère.
  - `numero`: Numéro de l'enchère.
  - `prix`: Prix de l'enchère.
  - `id_pairs`: Liste d'IDs supplémentaires pour l'enchère si nécessaire (code 18).

- **Usage**:
  - **Code 8 à 17**: Le message contient l'ID, le numéro, et le prix de l'enchère.
  - **Code 18**: Le message contient une liste d'IDs supplémentaires.

---

## Fonctionnement

1. **Décodage du Message**: 
   - Lorsque nous recevons un message, le premier octet est le **code** qui indique le type du message. 
   - En fonction de ce code, une fonction spécifique est appelée pour extraire les données du buffer et remplir la structure correspondante.

2. **Structure de données**:
   - Chaque code (par exemple, 1, 2, 4, 5, etc.) a une structure spécifique qui sera remplie à partir du message reçu.
   - Nous utilisons différentes fonctions (`make_struct_consensus`, `make_struct_rejoindre_enchere`, `make_struct_enchere`, etc.) pour créer les structures appropriées selon le code du message.

---

## Utilisation des Structures

### **Accéder aux Données d’un Message**

- Pour **consensus** (Code 1 ou 2), vous aurez accès aux données suivantes :
  - `res->pair->id` : ID de la paire.
  - `res->pair->sig` : Signature associée.
  - `res->mess` : Message de consensus.
  - `res->liste_pairs` : Liste des paires supplémentaires pour le code 2.

- Pour **rejoindre_enchere** (Code 4, 5, 6, 7, 51), vous aurez accès à :
  - `res->info->id` : ID de l'enchère.
  - `res->info->ip` : Adresse IP du pair.
  - `res->info->port` : Port du pair.
  - `res->info->cle` : Clé du pair.
  - `res->info_pairs` : Liste d'autres pairs dans le cas du code 7.

- Pour **enchere** (Code 8 à 18), vous aurez accès à :
  - `res->id` : ID de l'enchère.
  - `res->numero` : Numéro de l'enchère.
  - `res->prix` : Prix de l'enchère.
  - `res->id_pairs` : Liste d'IDs supplémentaires dans le cas du code 18.

### **Fonctions Utiles**

- **`reseau_to_structure`** : Cette fonction transforme un buffer réseau en une structure de message en fonction du code du message.
- **`code_to_contenu_message`** : Elle crée le contenu du message en fonction du code.
- **Fonctions de libération** (comme `free_consensus`, `free_rejoindre_enchere`, etc.) sont utilisées pour libérer correctement la mémoire après l'utilisation des structures.

---

## Conclusion

- Chaque type de message est associé à un code spécifique. En fonction du code, une structure particulière est utilisée pour stocker les données du message.
- Ces structures doivent être manipulées en fonction du code correspondant, et les champs doivent être accédés en fonction de ce qui est pertinent pour ce code.
