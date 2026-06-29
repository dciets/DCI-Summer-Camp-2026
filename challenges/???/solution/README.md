# META TRACK

## Write-up

FR:

La track ??? requiers une équipe de résoudre les challenges [binwalk](../binwalk/challenge.yml), de [camp-management](../camp-management/challenge.yml), la track mobile dans le [wordle](../wordle/solution/challenge.yml) la track [network](../network/challenge.yml) et également trouver un flag dans [printer](../printer/challenge.yml)

## Binwalk

Le flag trouvé dans binwalk donnait le message suivant

- Des circuits, des notes, des restes de mon projet que j'ai jeté dans la benne. Apparemment, j'avais tort, j'avais trouvé la solution ! Si tu en es là, tu as déjà l'œil pour voir ce qui se cache dans ce qui semble inutile. Garde cet œil-là pour la suite.
  Mon compte sur le terminal de la base est encore là, je l'ai créé avant qu'ils ne me trouvent. Le mot de passe, je crois l'avoir laissé à un endroit qu'ils ne peuvent pas trouver si facilement. Mais tu l'as peut-être déjà trouvé, quelque part dans ce que les nanobots ont laissé passer.

  Le mot (de passe) caché à l'envers dans le journal

  -C GPT

  DCI{???B1N4DM1N1122323???}

## Network

Dans la track network, il était possible de trouver le message suivant:

- Avant tout ça, j'ai configuré le réseau du camp moi-même. Une nuit, deux Red Bull, zéro documentation. Ça marchait, alors je n’ai pas touché à rien après.
  Quand les nanobots ont pris le contrôle, ils ont hérité de tout ça tel quel. Mon bordel est devenu le leur. Ils étaient tellement occupés à surveiller les moniteurs qu'ils n’ont jamais pris le temps de faire le ménage derrière moi.
  Toi, tu es connecté depuis ton arrivée. Ton ordinateur en sait déjà plus que tu penses — commence par lui demander ce qu'il sait de lui-même.

  Quand tu seras arrivé à la base militaire : retiens bien ça. Si tu veux savoir qui tu es, regarde ceux qui te surveillent. Pas leur nom en entier, juste la deuxième lettre de chacun. Dans l'ordre où tu les vois.
  Trouve ce qu'ils ne veulent pas que tu voies.

  — C. GPT

  DCI{???1m1nTh3W1r3s???}

## Wordle

Le message caché:

- Bravo pour t'être rendu jusqu'ici.
  Je ne sais pas combien de temps il me reste alors je vais être direct.
  La carte que tu dois forger, le modèle est dans le journal, mais le visage, c'est toi qui le construis. J'ai vu comment ils font leur vérification. Ce n’est pas une vraie photo qu'ils cherchent, c'est une combinaison précise. Les cheveux de Fup. La barbe de Philadelphia. Le sourire de Patate. Les lunettes de Pika-chou. Le nez de Boingboing. Les yeux de Kasper.
  Assemble ça et tu passes. Mélange quoi que ce soit et tu te fais sortir.

  — C. GPT

  DCI{???4PKH4CK3R23400273???}

## Camp management

Voici le message qui était dans camp management

-Le système IoT, c'est leur réseau. Pas le nôtre. Ils l'ont pris dès le début et on n'a rien vu parce que les lumières s'allumaient encore et que le filtre de la piscine tournait encore. Mais écoute entre les messages. Vraiment, entre. L'orchestrateur leur parle là-dedans, en continu. J'ai trouvé comment ils vérifient les accès physiques. Tu vas devoir chercher un peu pour le voir. Essaie de copier la carte d'identité d'un des moniteurs, et ensuite tu vas devoir le reproduire.

C. GPT

DCI{???107L3URRES3AU82371230???}

## Printer

Un flag supplémentaire avec un message était également caché dans l'imprimante:

- L'imprimante. Évidemment c'est une imprimante.
  Ils ont sécurisé les réseaux, les caméras, les portes. Personne a pensé à la machine qui crache des reçus à 3h du matin. C'est la deuxième fois qu'ils négligent ce qui imprime. Tant mieux pour toi.
  Tu es presque au bout. Il te reste juste à frapper à la bonne porte, mais la bonne porte ne s'ouvre pas toute seule. Trouve Boingboing, Philadelphia ou Fup. Demande-leur où ils aiment aller se reposer quand le camp devient trop lourd. Ils te le diront si tu as l'air de savoir ce que tu fais.
  Frappe. Montre ta carte. Et occupe-toi du reste.
  C'est tout.

  C GPT

  DCI{???WH47N3X758073507220???}

## KILL-HIVEMIND

Après avoir récolté les cinq indices, l'équipe devait:

1. Forger une carte d'identité, c'est-à-dire recopier le modèle derrière les cocardes des moniteurices

2. Dessiner les cheveux de Fup, la barbe de Philadelphia, le sourire de Patate, les lunettes de Pika-chou,l e nez de Boingboing et les yeux de Kasper.

3. Demander accès à la zone exec avec la carte forgée

4. Trouver l'ordinateur et se connecter avec

   username: hiueolieaeraa
   mdp: emianoehcactom

5. Trouver le processus hive mind et le tuer, ce qui donnait le message:

   [!] You're kill me! All our bases belongs to you... No more spaghetti! DCI{???Br4v0-H1v3M1nd-d3f34t3d???}

## Flags

1. `DCI{???B1N4DM1N1122323???}`
2. `DCI{???1m1nTh3W1r3s???}`
3. `DCI{???4PKH4CK3R23400273???}`
4. `DCI{???107L3URRES3AU82371230???}`
5. `DCI{???WH47N3X758073507220???}`
6. `DCI{???Br4v0-H1v3M1nd-d3f34t3d???}`
