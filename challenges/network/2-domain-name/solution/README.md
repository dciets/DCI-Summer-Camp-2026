# Option 15 : Nom de domaine

## Write-up

FR:

Le serveur DHCP envoie l'option 15 (domain-name) dans ses réponses OFFER. Cette option contient le nom de domaine de la base, mais sous une forme inhabituelle : `DCI.7h15154c7u4lly4fl46-5WJp1jsO.ctf`.

Pour obtenir la valeur un simple `ipconfig /all` suffit.

Sinon, sur Wireshark, l'option 15 est directement en clair

Sur linux, la manière la plus simple est de get les options de nmcli ou d'utiliser le status de networkctl.

Avec nmcli, ça donne ça:

```txt
❯ nmcli -f all device show wlp1s0 | grep -i dhcp
DHCP4.OPTION[1]:                        dhcp_client_identifier = 01:fc:b0:de:18:07:f9
DHCP4.OPTION[2]:                        dhcp_lease_time = 4000
DHCP4.OPTION[3]:                        dhcp_server_identifier = 10.110.0.31
DHCP4.OPTION[4]:                        domain_name = DCI.7h15154c7u4lly4fl46-5WJp1jsO.ctf
...
```

Il ne reste qu'à remplacer les . par des {} tel que spécifié et on a le flag.

EN:

The DHCP server sends option 15 (domain-name) in its OFFER responses. This option contains the base domain name, but in an unusual form: `DCI.7h15154c7u4lly4fl46-5WJp1jsO.ctf`.

To obtain the value, a simple `ipconfig /all` suffice.

Else, on Wireshark, the option 15 is readily available.

## Flag

`DCI{7h15154c7u4lly4fl46-5WJp1jsO}`
