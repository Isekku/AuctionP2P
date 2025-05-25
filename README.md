# Projet AuctionP2P

Ce projet simule un système d’enchères en pair-à-pair (P2P) sur IPv6 avec multidiffusion.

## 🔧 Compilation

Pour compiler le projet, il suffit de lancer :

```bash
make
```

## 🚀 Lancement

Pour lancer un pair d’enchère :

```bash
./auctionP2P <adresse_personnelle> <port_personnel> <addresse_liaison> <port_liaison> <id_souhaité> <interface>
```

Chaque exécution lance un nouveau pair. On peut en lancer autant qu'on veut.

À l’exécution, il faut préciser les paramètres suivants :
- IP du pair
- Port du pair
- Adresse multicast (IPv6)
- Port multicast
- ID du pair
- Interface réseau

## 📝 Commandes disponibles

Une fois le programme lancé, vous pouvez entrer les commandes suivantes :

- `init : <prix>`

  Exemple :  
  ```bash
  init : 34
  ```
  Initialise une vente aux enchères avec un prix de départ.

- `proposition : <numv> <prix>`

  Exemple :  
  ```bash
  proposition : 2 50
  ```
  Fait une proposition de 50 sur le numéro de vente 2.

- `quit :`

  Quitte proprement le système d’enchère.

## 💡 Remarques

- Toutes les communications se font en IPv6.
- Le système est conçu pour être distribué : chaque pair peut initier ou rejoindre une enchère.
