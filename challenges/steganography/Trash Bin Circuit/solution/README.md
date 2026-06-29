# Bin Cleanup
## Write-up (Fr)
Pour commencer, tu remarques que tu as une image avec une séquence binaire et un circuit. Si cette deuxième image t'es étrangère, un peu de recherche et tu trouveras des "logic gate cheat sheet"s ou logic gate est "Porte logique" en français.

Une autre chose que tu vas peut-être remarquer est qu'il y a des pointillés étranges au bas de l'image. Peut-être du texte ?

Il y a plusieurs manières d'inspecter l'image et de trouver ce qui est caché. Je l'ai fait avec [Forensically](https://29a.ch/photo-forensics/#forensic-magnifier). Tu peux simplement survoler l'espace étrange pour voir le texte apparaître, ou jouer avec les paramètres pour révéler le texte. Tu peux même utiliser paint avec le sceau, ou d'autre outil graphiques.

C'est ce que tu devrais prendre du fichier trash_circuit:
![portes logiques et texte dévoilé](./solution.png)

Le texte caché révèle "53cur3P455w0rd_4b19251cd53926d80079", mais si tu l'essaies, tu verras que ce n'est pas le flag. Ce serait trop facile et à quoi servent le binaire et les portes logiques de toute façon ?

Le nombre "d'entrées" du circuit correspond au nombre de bits par ligne sur l'essuie-tout. Tu peux soit faire de la magie avec du code, ou y aller à la main.

Voici un fichier avec les solutions pour chaque ligne:
- [Portes résolues](solvedGates.pdf)

Les sorties:
```
01101010
01100111
01101101
01100001
01110100
01101101
01100100
01011010
```

Tu peux utiliser ton décodeur binaire favori(cyberchef, dcode ...) pour terminer avec:
`jgmatmdZ`

C'est quoi ça ? Tu le sais peut-être déjà, mais si ce n'est pas le cas, ce dfi mentionne que des choses sont collés à la benne à ordure. Trash Bin en anglais. Il y a quelque chose qui s'appelle Pastebin qui agit comme un presse-papier en ligne (plus ou moins).

Tu peux essayer cette extension avec un lien pastebin: https://pastebin.com/jgmatmdZ.

Tu verras que ce pastebin existe ! Mais il faut un mot de passe ... heureusement pour toi, il y avait un "mot de passe sécuritaire" inclu avec le circuit.

Ceci te donne accès à une sorte de texte binaire avec le titre "5c4nM3 1f Y0u C4n" ou scane moi si tu peux:

```
11111110010010001001001111111 10000010100111011001101000001 10111010111110110100101011101 10111010011100011111001011101 10111010100001101001101011101 10000010110100010101001000001 11111110101010101010101111111 00000000110010000111000000000 11010011001001101010001110110 11110100001101001111001100001 11111011111000101101000011100 11111001000001000000101101010 01101010000011000110111101111 11110001101110110100111101011 11001010110011001010111001111 10110101110010101111111001110 10110110001101100011111000010 00011000100001011000011110111 10000010110001100111111000100 00011100101100101111101000110 10001010011110001010111110001 00000000111111001111100010010 11111110110110100101101010010 10000010011111001000100010111 10111010001110001010111111100 10111010100100111111111101001 10111010001111110000010010101 10000010111100100100100010101 11111110110001000001101010110
```

"Scanning" est quelque chose de visuel. Tu peux utiliser un outil comme https://www.dcode.fr/binary-image pour générer une image. La largeur de l'image est définie à "29", ce qui corresponds au nombre de bits entre chaque espace.

Tu auras finalement un petit code QR sur lequel tu peux zoomer et lire avec ton téléphone ou encore prendre une capture et le lire sur ton ordinateur pour obtenir le flag.
## Flag
`DCI{Hum4nsC4nSc4nT00_53b03ad8f4e6ea2f7905}`
## Write-up (En)
First, you notice that you have binary sequences and a circuit image. If that second image seems alien to you, a bit of research can quickly get you a "logic gate cheat sheet".

Another thing that you might notice is that there seems to be a weird dotted line at the bottom, perhaps text ? 

There are multiple ways to inspect the image and find what is hidden. I did so with [Forensically](https://29a.ch/photo-forensics/#forensic-magnifier). You can simply hover over the strange area to see text being revealed or play with the settings to reveal the whole thing. You can even use Paint along with the bucket or other graphic tools.

This is what you should take from the trash_circuit file:
![solved gates and text revealed](./solution.png)

The revealed text shows "53cur3P455w0rd_4b19251cd53926d80079", but if you try it, you will notice that it isn't the flag. It would also seem too easy as what are those gates and numbers for anyways ?

The number of "inputs" from the circuit corresponds to the number of digits per entry on the napkin. You can then either work some code magic to get the output, or work these by hand.

Here is a file with the solution for each entry:
- [Solved Gates](solvedGates.pdf)

The outputs:
```
01101010
01100111
01101101
01100001
01110100
01101101
01100100
01011010
```

You can use your favorite binary decoder (cyberchef, dcode ...) to end up with:
`jgmatmdZ`

What is that ? You might already know, but if you don't, this challenge mention things stuck to a trash bin. There's something called Pastebin that acts as a web clipboard (sort of).

You can try this extension as a pastebin link: https://pastebin.com/jgmatmdZ.

You will see that this pastebin does exist ! But it requires a password ... Lucky you, there was a "secure password" included with the circuit.

This grants you access to some binary looking text with the title "5c4nM3 1f Y0u C4n":

```
11111110010010001001001111111 10000010100111011001101000001 10111010111110110100101011101 10111010011100011111001011101 10111010100001101001101011101 10000010110100010101001000001 11111110101010101010101111111 00000000110010000111000000000 11010011001001101010001110110 11110100001101001111001100001 11111011111000101101000011100 11111001000001000000101101010 01101010000011000110111101111 11110001101110110100111101011 11001010110011001010111001111 10110101110010101111111001110 10110110001101100011111000010 00011000100001011000011110111 10000010110001100111111000100 00011100101100101111101000110 10001010011110001010111110001 00000000111111001111100010010 11111110110110100101101010010 10000010011111001000100010111 10111010001110001010111111100 10111010100100111111111101001 10111010001111110000010010101 10000010111100100100100010101 11111110110001000001101010110
```

Scanning is something visual. You can use a tool like https://www.dcode.fr/binary-image to generate an image. The width of the image being set to "29", which corresponds with the number of digits between each space.

You finally get this tiny QR code that you can zoom in on to scan either with your phone or screenshot and search with your computer to get the flag.
## Flag
`DCI{Hum4nsC4nSc4nT00_53b03ad8f4e6ea2f7905}`
