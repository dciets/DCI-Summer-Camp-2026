# Option 43 : Message Vendeur

## Write-up

FR:

L'option 43 (Vendor-Specific Information) contient un ou plusieurs TLV : Type (1 octet) + Longueur (1 octet) + Valeur (N octets), terminé par `0xFF`.

Dans un premier temps, il faut modifier sa configuration réseau pour obtenir l'option 43.

Avec `dhclient`, on peut juste ajouter dans le `/etc/dhcp/dhclient.conf` l'option suivante:

```txt
request subnet-mask, broadcast-address, time-offset, routers,
        domain-name, domain-name-servers, domain-search, host-name,
        netbios-name-servers, netbios-scope, interface-mtu,
        rfc3442-classless-static-routes, ntp-servers,
        # Option importante
        vendor-encapsulated-options;
```

Maintenant, lorsque l'on exécute `dhclient -d -v`, on obtient l'information demandée.

Pour capturer la réponse DHCP, on peut la prendre directement de Wireshark ce qui donne `011a44434937316d376833763364306e30772d6a4e357763395166ff`.

Après, on peux juste HexDecode la value ou lire les caractères un par un dans la vue sur wireshark

La valeur ASCII du TLV de type 1 contient le flag.

Note importante, à ce point, il est pris pour acquis que le participant comprends et réalise que la track the challenge est à propos du DHCP et des options bizarres qu'on peut y trouver.  `dhclient` permet de demander toutes les options aisément et une bonne stratégie pour cette track à ce point est de littéralement tout demander ce qui est dans la spec.

EN:

Option 43 (Vendor-Specific Information) contains one or more TLVs: Type (1 byte) + Length (1 byte) + Value (N bytes), terminated by 0xFF.

To capture the DHCP response, you can grab it directly from Wireshark, which gives `011a44434937316d376833763364306e30772d6a4e357763395166ff`.

Then you can just hex-decode the value, or read the characters one by one in Wireshark's view.

The ASCII value of the type-1 TLV contains the flag.

Note: at that point, it is taken for grated that the player knows and understands that the track is about DHCP and the weird options that are possible to find within it.  `dhclient` allows to ask for each and any option and a good strategy for the track is to simply ask for all the options within the spec.

## Flag

`DCI{1m7h3v3nd0rn0w-jN5wc9Qf}`
