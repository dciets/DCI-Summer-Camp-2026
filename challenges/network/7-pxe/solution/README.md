# Options 66/67 : Fichier de Démarrage

## Write-up

FR:

Étape 1 — Repérer les options PXE
Dans le DHCP OFFER (Wireshark), repérer :

Option 66 (TFTP Server Name) : 10.110.0.41
Option 67 (Bootfile Name) : flag.txt (ou le nom du fichier .ipxe/kernel selon config finale)

Étape 2 — Booter via PXE
Option A — QEMU avec carte réseau en bridge/tap
bashqemu-system-x86_64 \
  -m 1024 \
  -boot n \
  -netdev tap,id=net0,ifname=tap0,script=no,downscript=no \
  -device e1000,netdev=net0,mac=52:54:00:12:34:56 \
  -vnc :0

Nécessite que tap0 soit sur le même segment réseau (bridge) que le serveur DHCP/TFTP — le participant doit ponter sa carte réseau physique avec l'interface QEMU.

Option B — Machine physique

Configurer le BIOS/UEFI pour booter en PXE (Network Boot).
La machine envoie un DHCPDISCOVER.
Le serveur Kea (classe PXEClient) répond avec options 66/67 pointant vers le kernel/initrd/netboot.ipxe.
La chaîne PXE → iPXE → kernel/initrd se déroule automatiquement.

Étape 3 — Observer le wallpaper

Le système Linux minimal boote (probablement en mode live, environnement graphique minimal).
Le bureau affiche un wallpaper.
Le flag est visible/lisible directement sur l'image de fond d'écran.

EN:

Step 1 — Identify the PXE options
In the DHCP OFFER (Wireshark), identify:

Option 66 (TFTP Server Name): 10.110.0.41
Option 67 (Bootfile Name): flag.txt (or the .ipxe/kernel filename depending on final config)

Step 2 — Boot via PXE
Option A — QEMU with a bridged/tap network interface
bashqemu-system-x86_64 \
  -m 1024 \
  -boot n \
  -netdev tap,id=net0,ifname=tap0,script=no,downscript=no \
  -device e1000,netdev=net0,mac=52:54:00:12:34:56 \
  -vnc :0

Requires tap0 to be on the same network segment (bridge) as the DHCP/TFTP server — the participant must bridge their physical network interface with the QEMU interface.

Option B — Physical machine

Configure the BIOS/UEFI to boot via PXE (Network Boot).
The machine sends a DHCPDISCOVER.
The Kea server (PXEClient class) responds with options 66/67 pointing to the kernel/initrd/netboot.ipxe.
The PXE → iPXE → kernel/initrd chain proceeds automatically.

Step 3 — Observe the wallpaper

The minimal Linux system boots (likely in live mode, minimal graphical environment).
The desktop displays a wallpaper.
The flag is visible/readable directly on the wallpaper image.

## Flag

`DCI{0fc0ur537h3r3150n3h3r3-64fQGyzU}`
