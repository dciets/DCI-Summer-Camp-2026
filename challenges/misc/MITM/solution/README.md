# MITM

## Solution (FR)

Quand on lance le proxy et qu'on execute le programme client, on reçoit l'erreure suivante:
`protocol error: invalid magic number, expected: MEOW`

En fouillant dans le client, on voit que le MAGIC est défini à `MITM` et non `MEOW`.

Le proxy envoie donc le mauvais MAGIC. On peut juste patch le proxy pour envoyer le bon MAGIC.

We run it again annnnd... une autre erreur:
`protocol error: unsupported version `

Bon, on a moins d'information. Le proxy envoie la version 2.12.1. On remarque que le header à un field version. 
On peut mettre un breakpoint dans le proxy pour voir ce que le client envoie comme version.
![version](version.png)

On remarque 2 choses:
- Le client envoie la version 3.14.9
- Le client timeout après moins d'une seconde

Un peu chiant, mais rien qui dérange nos opérations. Une chance qu'il ne faut pas reverse le client!!

Si on patch le proxy pour envoyer la bonne version, on reçoit une autre erreur:
```
Initial block hex: 4b84ddea966f009273f187d79e04dead26004e4a83993ef3713173ebfcf211f706756e67f730ae49093b3504dd9f2375d1569f6565f0c695c047ab98590bfc2c
Requested block index: 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
```

Ok, c'est beaucoup d'information qui veut pas dire grand chose. Il est temps d'aller un peu plus en profondeur dans le proxy.

Une des fonctions qui saute à l'oeil est la fonction `dispatch` qui reçoit les packets du client et envoie les réponses.
```python
def dispatch(self, client_socket: socket.socket, header: Header, payload: bytes):
    match header.packet_type:
        case PacketType.CREATE_SESSION:
            response_packet = self.session_created_packet(header)
            self.send_packet(client_socket, response_packet)
        case PacketType.VALIDATE_BLOCK:
            response_packet = self.validate_block_packet(
                header,
                payload
            )
            self.send_packet(client_socket, response_packet)
        case PacketType.GET_NEXT_BLOCK_INDEX:
            response_packet = self.get_next_block_index_packet(header)
            self.send_packet(client_socket, response_packet)
        case PacketType.ERROR:
            raise Exception(f"Received error packet")
        case _:
            self.send_packet(
                client_socket, self.error_packet("Unknown packet type")
            )
```
En ajoutant un petit print du packet_type, on voit le flow de communication:
```
PACKET TYPE: PacketType.CREATE_SESSION
PACKET TYPE: PacketType.GET_NEXT_BLOCK_INDEX
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
...
```

Si on met un print dans la fonction pour créer une session, on obtient ces informations:

```
Created session 283d794231d5f6678ee9cc8829cb51ca with initial block 55edb89a782e09731f9e9367c95c24f53af92df26ab41301dfc819d0f3878c30b51ad2cf929a02aa1319a01ccc62ba4fbc409e62df51f5df47156b81fa7350fe and blocks order [0, 32, 11, 77, 73, 76, 96, 74, 78, 31, 90, 48, 36, 43, 14, 91, 38, 80, 46, 26, 28, 17, 63, 54, 39, 24, 64, 20, 41, 1, 81, 84, 71, 27, 72, 51, 23, 85, 13, 6, 68, 94, 22, 3, 16, 93, 57, 98, 7, 9, 52, 86, 65, 34, 45, 37, 82, 5, 10, 53, 18, 56, 42, 15, 59, 83, 58, 44, 8, 49, 29, 79, 88, 35, 99, 67, 66, 87, 33, 70, 60, 30, 47, 55, 50, 89, 95, 69, 62, 40, 97, 12, 2, 92, 25, 19, 4, 75, 21, 61]
```

On remarque:
- Il y à 100 blocks
- Le block initial est le même que celui printé par le client.

On passe au prochain type: get_next_block_index. Il ne fait que get le premier index de la liste blocks_order et l'envoie au client. 

Finalement, on passe au type interessant: VALIDATE_BLOCK. Lui aussi ne fait qu'envoyer le block au serveur crypto, qui lui fait la validation, mais on reçoit une erreur interessante:
`INVALID BLOCK: Block mismatch at byte 0`

On sait donc quel byte est différent entre le block envoyé par le client et celui attendu par le serveur crypto. 

On peut donc patch le proxy pour envoyer un byte différent à chaque validation, jusqu'à ce que notre erreur change. J'ajoute un counter qui incrémente jusqu'à ce qu'on obtienne une erreur différente de `Block mismatch at byte 0`.

On à 50 essais, donc en incrémentant le byte à chaque fois, on à environ 20% de chances de tomber sur le bon byte.

Éventuellement on tombe sur ça:
```
Initial block hex: 345fbf86ee1c2142520eca28bb7229fef4ae3d506dc07b8cb127df34b521911b44469dc6859a7cb837900528c18b68965f5f9aa7e02a8cb5e971be7e16e58d10
Requested block index: 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
```

Great! En checkant les logs que j'ai ajouté au proxy, il y à ça:
```
NEW MISMATCH | BYTE : 0x10
PACKET TYPE: PacketType.VALIDATE_BLOCK
Validating block for session d2c123a531950aad2086594e3f565e75 with block 105fbf86ee1c2142520eca28bb7229fef4ae3d506dc07b8cb127df34b521911b44469dc6859a7cb837900528c18b68965f5f9aa7e02a8cb5e971be7e16e58d10
```

En le reroulant quelques fois, on remarque quelque chose:
- BYTE 0x15 -> 15dd8e75ce75006e326543ec33b20c88877f7cde54d91f31f99fc0f0c3c0818ac0eb91cc0fdf74cf8499e08e5a7094494c9d8e5524003ccc4c5fa5b8dc5b9315
- BYTE 0x1b -> 1bb5bca402830fd550a2462b216ae6b50abe85c8c6083ee2da62f7f4d9be6510a08b146eb62cbf5afed2d2c10d262bb9ae91940814cee8f210f002ff9596481b

Bref, le premier byte est identique au dernier byte. Si on utilise cette information pour utiliser le dernier byte du block initial à la place du premier byte, on peut bouger d'une position à l'autre jusqu'à ce qu'on trouve une correspondance.

Après quelques itérations, on se rend compte que le byte attendu x est le byte n-x.

On tente ça et ça marche et on obtient le flag: DCI{c0df09b1-dc1c-4b46-a46b-336366c04cd4}

## Solution (EN)

When we start the proxy and run the client program, we get the following error:
`protocol error: invalid magic number, expected: MEOW`

Looking through the client code, we see that the MAGIC is set to `MITM` instead of `MEOW`.

So the proxy is sending the wrong MAGIC. We can just patch the proxy to send the correct MAGIC.

We run it again and... another error:
`protocol error: unsupported version `

Well, we have less information. The proxy sends version 2.12.1. We notice that the header has a version field. 
We can set a breakpoint in the proxy to see what version the client sends.
![version](version.png)

We notice two things:
- The client sends version 3.14.9
- The client times out after less than a second

A bit annoying, but nothing that disrupts our operations. Luckily, we don’t have to reverse engineer the client!!

If we patch the proxy to send the correct version, we get another error:
```
Initial block hex: 4b84ddea966f009273f187d79e04dead26004e4a83993ef3713173ebfcf211f706756e67f730ae49093b3504dd9f2375d1569f6565f0c 695c047ab98590bfc2c
Requested block index: 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
```

Okay, that’s a lot of information that doesn’t mean much. It’s time to dig a little deeper into the proxy.

One of the functions that stands out is the `dispatch` function, which receives packets from the client and sends responses.
```python
def dispatch(self, client_socket: socket.socket, header: Header, payload: bytes):
    match header.packet_type:
        case PacketType.CREATE_SESSION:
            response_packet = self.session_created_packet(header)
            self.send_packet(client_socket, response_packet)
        case PacketType.VALIDATE_BLOCK:
            response_packet = self.validate_block_packet(
                header,
                payload
            )
            self.send_packet(client_socket, response_packet)
        case PacketType.GET_NEXT_BLOCK_INDEX:
            response_packet = self.get_next_block_index_packet(header)
            self.send_packet(client_socket, response_packet)
        case PacketType.ERROR:
            raise Exception(f“Received error packet”)
        case _:
            self.send_packet(
                client_socket, self.error_packet(“Unknown packet type”)
            )
```
By adding a small print statement for the packet_type, we can see the communication flow:
```
PACKET TYPE: PacketType.CREATE_SESSION
PACKET TYPE: PacketType.GET_NEXT_BLOCK_INDEX
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
PACKET TYPE: PacketType.VALIDATE_BLOCK
...
```

If we add a print statement to the function that creates a session, we get this information:
```
Created session 283d794231d5f6678ee9cc8829cb51ca with initial block 55edb89a782e09731f9e9367c95c24f53af92df26ab41301dfc819d0f3878c30b51ad 2cf929a02aa1319a01ccc62ba4fbc409e62df51f5df47156b81fa7350fe and block order [0, 32, 11, 77, 73, 76, 96, 74, 78, 31, 90, 48, 36, 43, 14, 91, 38, 80, 46, 26, 28, 17, 63, 54, 39, 24, 64, 20, 41, 1, 81, 84, 71, 27, 72, 51, 23, 85, 13, 6, 68, 94, 22, 3, 16, 93, 57, 98, 7, 9, 52, 86, 65, 34, 45, 37, 82, 5, 10, 53, 18, 56, 42, 15, 59, 83, 58, 44, 8, 49, 29, 79, 88, 35, 99, 67, 66, 87, 33, 70, 60, 30, 47, 55, 50, 89, 95, 69, 62, 40, 97, 12, 2, 92, 25, 19, 4, 75, 21, 61]
```

We note:
- There are 100 blocks
- The initial block is the same as the one printed by the client.

We move on to the next type: get_next_block_index. It simply retrieves the first index from the blocks_order list and sends it to the client. 

Finally, we move on to the interesting type: VALIDATE_BLOCK. It, too, simply sends the block to the crypto server, which validates it, but we receive an interesting error:
`INVALID BLOCK: Block mismatch at byte 0`

We now know which byte differs between the block sent by the client and the one expected by the crypto server. 

We can therefore patch the proxy to send a different byte with each validation, until our error changes. I’m adding a counter that increments until we get an error other than `Block mismatch at byte 0`.

We have 50 attempts, so by incrementing the byte each time, we have about a 20% chance of finding the right byte.

Eventually, we’ll find this:
```
Initial block hex: 345fbf86ee1c2142520eca28bb7229fef4ae3d506dc07b8cb127df34b521911b44469dc6859a7cb837900528c18b68965f5f9aa7e02a8 cb5e971be7e16e58d10
Requested block index: 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 0
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
INVALID BLOCK: Block mismatch at byte 1
```

Great! Checking the logs I added to the proxy, there's this:
```
NEW MISMATCH | BYTE : 0x10
PACKET TYPE: PacketType.VALIDATE_BLOCK
Validating block for session d2c123a531950aad2086594e3f565e75 with block 105fbf86ee1c2142520eca28bb7229fef4ae3d506dc07b8cb127df34b521911b4446 9dc6859a7cb837900528c18b68965f5f9aa7e02a8cb5e971be7e16e58d10
```

After running it a few times, we notice something:
- BYTE 0x15 -> 15dd8e75ce75006e326543ec33b20c88877f7cde54d91f31f99fc0f0c3c0818ac0eb91cc0fdf74cf8499e08e5a7094494c9d8e552400 3ccc4c5fa5b8dc5b9315
- BYTE 0x1b -> 1bb5bca402830fd550a2462b216ae6b50abe85c8c6083ee2da62f7f4d9be6510a08b146eb62cbf5afed2d2c10d262bb9ae91940814cee8f21 0f002ff9596481b

In short, the first byte is identical to the last byte. If we use this information to substitute the last byte of the initial block for the first byte, we can shift from one position to another until we find a match.

After a few iterations, we realize that the expected byte x is the n-xth byte.

We try this, and it works, and we get the flag: DCI{c0df09b1-dc1c-4b46-a46b-336366c04cd4}

## Flag
`DCI{c0df09b1-dc1c-4b46-a46b-336366c04cd4}`