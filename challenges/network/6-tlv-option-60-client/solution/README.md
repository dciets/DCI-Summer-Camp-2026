# Option 60 : Classe Vendeur Secrète

## Write-up

FR:

Le serveur DHCP inspecte l'option 60 (Vendor Class Identifier) des requêtes entrantes. Si cette option contient la chaîne `summercamp`, le serveur retourne un option 43 différent avec un flag spécial.

Il faut forger une requête DHCP DISCOVER contenant `option 60 = "summercamp"`.

```bash
sudo dhclient -v -cf <(echo 'send vendor-class-identifier "summercamp";') eth0
# Lire la réponse et extraire l'option 43
```

Le flag se trouve dans la valeur ASCII de l'option 43 de la réponse OFFER.  Encodé de la même manière que le challenge 3/8 l'était.

EN:

The DHCP server inspects option 60 (Vendor Class Identifier) in incoming requests. If this option contains the string `summercamp`, the server returns a different option 43 with a special flag.

You need to forge a DHCP DISCOVER request containing `option 60 = "summercamp"`.

```bash
sudo dhclient -v -cf <(echo 'send vendor-class-identifier "summercamp";') eth0
# Read the response and extract option 43
```

The flag is in the ASCII value of option 43 in the OFFER response.  Encoded the same way the challenge 3/8 was.

## Flag

`DCI{l00k1n63v3nh4rd3r-tJqvsQF5}`
