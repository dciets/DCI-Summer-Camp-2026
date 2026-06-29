# Exploration

## Write-up

FR:

Explorer les adresses IP dans le range 10.110.0.0-255 avec un angry ip scanner va faire répondre le routeur et les switches de l'événement.

Si on nmap, on voit le port 22 (SSH) d'ouvert, en se SSHant, on voit:

```txt
Complexe militaire de l'
 ______  __                  __    __                       ______
/      |/  |                /  |  /  |                     /      \
$$$$$$/ $$ |  ______        $$ |  $$ |  ______    ______  /$$$$$$  |__    __
  $$ |  $$ | /      \       $$ |__$$ | /      \  /      \ $$ |_ $$//  |  /  |
  $$ |  $$ |/$$$$$$  |      $$    $$ |/$$$$$$  | $$$$$$  |$$   |   $$ |  $$ |
  $$ |  $$ |$$    $$ |      $$$$$$$$ |$$    $$ | /    $$ |$$$$/    $$ |  $$ |
 _$$ |_ $$ |$$$$$$$$/       $$ |  $$ |$$$$$$$$/ /$$$$$$$ |$$ |     $$ \__$$ |
/ $$   |$$ |$$       |      $$ |  $$ |$$       |$$    $$ |$$ |     $$    $$ |
$$$$$$/ $$/  $$$$$$$/       $$/   $$/  $$$$$$$/  $$$$$$$/ $$/       $$$$$$$ |
                                                                   /  \__$$ |
                                                                   $$    $$/
                                                                    $$$$$$/
Military complex.
Tout acces non-autorise est strictement interdit
Unauthorized access is strictly prohibited
Flag: DCI{1kn0wh0w7055h-lc3d26j6}
```

EN:

Here's the English translation:

---

Scanning IP addresses in the range 10.110.0.0-255 with an Angry IP Scanner will get responses from the event's router and switches.
If you nmap it, you can see port 22 (SSH) is open. Upon SSHing in, you see:

```txt
Complexe militaire de l'
 ______  __                  __    __                       ______
/      |/  |                /  |  /  |                     /      \
$$$$$$/ $$ |  ______        $$ |  $$ |  ______    ______  /$$$$$$  |__    __
  $$ |  $$ | /      \       $$ |__$$ | /      \  /      \ $$ |_ $$//  |  /  |
  $$ |  $$ |/$$$$$$  |      $$    $$ |/$$$$$$  | $$$$$$  |$$   |   $$ |  $$ |
  $$ |  $$ |$$    $$ |      $$$$$$$$ |$$    $$ | /    $$ |$$$$/    $$ |  $$ |
 _$$ |_ $$ |$$$$$$$$/       $$ |  $$ |$$$$$$$$/ /$$$$$$$ |$$ |     $$ \__$$ |
/ $$   |$$ |$$       |      $$ |  $$ |$$       |$$    $$ |$$ |     $$    $$ |
$$$$$$/ $$/  $$$$$$$/       $$/   $$/  $$$$$$$/  $$$$$$$/ $$/       $$$$$$$ |
                                                                   /  \__$$ |
                                                                   $$    $$/
                                                                    $$$$$$/
Military complex.
Tout acces non-autorise est strictement interdit
Unauthorized access is strictly prohibited
Flag: DCI{1kn0wh0w7055h-lc3d26j6}
```

---

The ASCII art banner and bilingual warning lines were left as-is since they're already part of the challenge flavor text (and half of it is already in English).

## Flag

`DCI{1kn0wh0w7055h-lc3d26j6}`
