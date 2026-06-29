# Informations cachées 
## Solution (FR)

### Niveau 1

Si on scan notre cocarde en nfc, on trouve un JSON qui contient le premier flag.

### Niveau 2

En analysant un peu plus le JSON, on se rend compte qu'il y à un ciphertext AES-256-CBC. La clée est splitée en 4 parties et cachés dans 4 type de cocardes différentes. Il faut donc se promener dans le camp pour trouver les 4 types et réassembler la clée pour décrypter le ciphertext et trouver le flag.

## Solution (EN)

### Level 1

If we scan our badge with NFC, we find a JSON that contains the first flag.

### Level 2

By analyzing the JSON a bit more, we realize that there is an AES-256-CBC ciphertext. The key is split into 4 parts and hidden in 4 different types of badges. So you have to walk around the camp to find the 4 types and reassemble the key to decrypt the ciphertext and find the flag.

## Flags
`DCI{1-d80ccbeb-c013-41e5-a743-35cddffa5ab7}`
`DCI{2-f548f097-ade0-40ed-88d0-e6c3a0aa3a3}`