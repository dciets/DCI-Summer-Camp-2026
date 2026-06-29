# Enregistrement DNS TXT

## Write-up

FR:

Grâce à l'option 119 décodée précédemment, tu connais les domaines de recherche de la base. L'un de ces sous-domaines possède un enregistrement DNS TXT contenant le flag.

Interroger le serveur DNS de la base (10.130.0.21) pour les enregistrements TXT :

```bash
# Requête TXT sur le domaine secret
dig TXT secret.ctf @10.130.0.21

# Ou avec nslookup
nslookup -type=TXT secret.ctf 10.130.0.21
```

La réponse DNS TXT contient directement le flag.

EN:

Thanks to the option 119 you decoded earlier, you know the base's search domains. One of these subdomains has a DNS TXT record containing the flag.

Query the base DNS server (10.130.0.21) for TXT records:

```bash
# TXT query on the secret domain
dig TXT secret.ctf @10.130.0.21

# Or with nslookup
nslookup -type=TXT secret.ctf 10.130.0.21
```

The DNS TXT response directly contains the flag.

## Flag

`DCI{y0u5h0uldh4v3f0r60773n7h150n-WoH21m2M}`
