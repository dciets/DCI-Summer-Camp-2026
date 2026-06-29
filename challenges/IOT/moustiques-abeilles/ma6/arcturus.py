#!/usr/bin/env python3
"""
Protocole Arcturus — Service de validation final
DCI Summer Camp 2026
"""
import socket
import threading
import hashlib

# Les 4 fragments récoltés dans les challenges 01-05
FRAGMENTS = {
    "cafetiere": "CAFETIERE-NORD-1973",   # chall 01 — journal MQTT
    "firmware":  "FIRMWARE-EST-1407",      # chall 02 — broker Node-RED
    "secteur":   "SECTEUR-NORD-7749",      # chall 03/04 — firmware + PCAP
    "dashboard": "ACCES-DASHBOARD-9921",   # chall 05 — flow Node-RED
}

FLAG = "DCI{4rcturus_4ct1v4t3d_n4n0b0ts_st0pp3d-YF4VzKoN}"
BANNER = """
╔══════════════════════════════════════════════════════╗
║         PROTOCOLE ARCTURUS — SYSTÈME FINAL           ║
║         Camp Été 2026 — Accès ultra-restreint        ║
║                                                      ║
║  "La seule façon d'arrêter ce qui vient."            ║
║                           — CGP Tremblay             ║
╚══════════════════════════════════════════════════════╝

Ce système requiert les 4 fragments de sécurité
récupérés dans l'infrastructure du camp.

"""

def handle_client(conn, addr):
    print(f"[+] Connexion depuis {addr}")
    try:
        conn.sendall(BANNER.encode())

        fragments_fournis = {}
        ordre = ["cafetiere", "firmware", "secteur", "dashboard"]
        labels = {
            "cafetiere": "Fragment 1 — Journal cafetière",
            "firmware":  "Fragment 2 — Firmware clôture",
            "secteur":   "Fragment 3 — Réseau insectes",
            "dashboard": "Fragment 4 — Dashboard admin",
        }

        for key in ordre:
            prompt = f"[ARCTURUS] {labels[key]} : "
            conn.sendall(prompt.encode())

            data = b""
            while not data.endswith(b"\n"):
                chunk = conn.recv(1)
                if not chunk:
                    return
                data += chunk

            value = data.decode().strip()

            if value != FRAGMENTS[key]:
                msg = f"\n[ERREUR] Fragment incorrect. Protocole abandonné.\n"
                conn.sendall(msg.encode())
                return

            fragments_fournis[key] = value
            conn.sendall(b"[OK]\n\n")

        # Tous les fragments sont corrects
        success = f"""
[ARCTURUS] Tous les fragments validés.
[ARCTURUS] Activation du Protocole Arcturus...
[ARCTURUS] Émission du signal d'arrêt sur fréquence 433MHz...
[ARCTURUS] Nanobots : DÉSACTIVÉS
[ARCTURUS] Clôture : OUVERTE
[ARCTURUS] Camp : LIBÉRÉ

[ARCTURUS] Bien joué. Claude GPT avait prévu ça.

FLAG : {FLAG}

"""
        conn.sendall(success.encode())
        print(f"[+] Flag délivré à {addr}")

    except Exception as e:
        print(f"[-] Erreur avec {addr}: {e}")
    finally:
        conn.close()

def main():
    HOST = "0.0.0.0"
    PORT = 4273  # ARCTURUS en leet approximatif

    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((HOST, PORT))
    server.listen(10)
    print(f"[ARCTURUS] Service en écoute sur {HOST}:{PORT}")

    while True:
        conn, addr = server.accept()
        t = threading.Thread(target=handle_client, args=(conn, addr))
        t.daemon = True
        t.start()

if __name__ == "__main__":
    main()