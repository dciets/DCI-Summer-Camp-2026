# Stage 1 — build inetutils 2.7 from source
# This is the last release vulnerable to CVE-2026-24061:
# the %U placeholder in the login command template passes the
# client-supplied USER env-var to /usr/bin/login without sanitisation.
FROM debian:bookworm-slim AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        libncurses-dev libreadline-dev libpam0g-dev \
    && rm -rf /var/lib/apt/lists/*

COPY src/inetutils-2.7.tar.gz /inetutils-2.7.tar.gz
# Only enable telnetd; the binary is produced at telnetd/telnetd inside the tree.
RUN tar xzf /inetutils-2.7.tar.gz \
    && cd inetutils-2.7 \
    && ./configure --quiet --enable-telnetd \
       --disable-telnet --disable-ftp --disable-ftpd \
       --disable-rsh --disable-rshd --disable-rcp \
       --disable-rlogin --disable-rlogind \
       --disable-tftp --disable-tftpd \
       --disable-ping --disable-ping6 --disable-traceroute \
    && make

# Stage 2 — compile the utmp presence daemon.
# Kept as a separate stage so the C toolchain never touches the runtime image.
FROM debian:bookworm-slim AS utmp-builder

RUN apt-get update && apt-get install -y --no-install-recommends \
        gcc libc6-dev \
    && rm -rf /var/lib/apt/lists/*

COPY src/utmp_presence.c /utmp_presence.c
RUN gcc -O2 -static -o /utmp_presence /utmp_presence.c \
    && strip /utmp_presence

# Stage 3 — runtime filesystem assembly (still needs a full OS for useradd etc.)
FROM debian:bookworm-slim AS runtime-prep

RUN apt-get update && apt-get install -y --no-install-recommends \
        openbsd-inetd \
        login \
        finger \
        fingerd \
    && rm -rf /var/lib/apt/lists/*

# Drop in the vulnerable telnetd binary produced by the builder stage.
COPY --from=builder    /inetutils-2.7/telnetd/telnetd /usr/sbin/in.telnetd
COPY --from=utmp-builder /utmp_presence               /usr/sbin/utmp_presence
COPY src/entrypoint.sh /entrypoint.sh
RUN chmod 755 /usr/sbin/in.telnetd /usr/sbin/utmp_presence /entrypoint.sh

# The director's account. Password is unguessable — the CVE is the only way in.
RUN useradd -m -s /bin/bash -c 'Marcel Blanchard' mblanchard \
    && echo 'mblanchard:xR9mP2vL7qK4bN6cT8wZ3' | chpasswd

# Lore files — copied from the host to keep the Dockerfile clean.
# .plan must be world-readable (fingerd runs as nobody).
# Home dir must be 755: fingerd skips .plan if the dir is group/world-writable.
COPY src/home/ /home/mblanchard/
# Root owns the home dir and all lore files — mblanchard can read and cd in,
# but cannot create, delete, or overwrite anything (directory not writable).
# fingerd (nobody) can still read .plan because files are world-readable.
RUN chown -R root:root /home/mblanchard \
    && chmod 755 /home/mblanchard \
    && find /home/mblanchard -type f -exec chmod 644 {} \;

# Flag — owned by root, placed outside mblanchard's home so no player can
# delete or overwrite it. The directory is root:mblanchard 710 so mblanchard
# can enter and read the file but cannot list, write, or remove anything.
RUN mkdir -p /flag \
    && echo 'DCI{Us3r_v4r_1nj3ct10n_r00t_byp4ss-w8kn7z39sxxg}' > /flag/flag.txt \
    && chown -R root:mblanchard /flag \
    && chmod 750 /flag \
    && chmod 040 /flag/flag.txt

# fingerd opens /run/utmp (via /var/run → /run symlink) to list logged-in
# sessions. /run is a tmpfs at runtime so it's empty in the built image —
# create the file here so it gets copied into the final scratch stage.
RUN touch /run/utmp /var/log/wtmp \
    && chmod 664 /run/utmp /var/log/wtmp

# Lock down /tmp — root-owned, not world-writable, so players can't use it
# as a scratch space or drop tools/files during the challenge.
RUN chmod 755 /tmp

# Serve telnet on 2323 (as root — required to call login) and
# finger on 79 (as nobody — no elevated privileges needed).
RUN printf '%s\n' \
      '2323 stream tcp nowait root   /usr/sbin/in.telnetd in.telnetd' \
      '79   stream tcp nowait nobody /usr/sbin/in.fingerd in.fingerd' \
    > /etc/inetd.conf

# Rename root to an unguessable random name so "root" is not a valid login.
# usermod refuses to rename root while UID 0 processes are running (exit 8),
# even from a secondary UID-0 account. Edit the auth files directly instead.
# The shell is set to /usr/sbin/nologin as a second barrier.
# inetd.conf is updated to reference the new name (still UID 0 internally).
RUN NEW_NAME="$(tr -dc 'a-z0-9' < /dev/urandom | head -c 16)" \
    && sed -i "s/^root:/${NEW_NAME}:/" /etc/passwd /etc/shadow /etc/group \
    # Blank the GECOS field and set home to /nonexistent using awk so fingerd
    # doesn't expose the renamed root account; also set nologin shell.
    && awk -F: -v OFS=: -v n="$NEW_NAME" \
       '$1==n{$5="";$6="/nonexistent";$7="/usr/sbin/nologin"}1' \
       /etc/passwd > /tmp/passwd.tmp && mv /tmp/passwd.tmp /etc/passwd \
    && sed -i "s/ root / ${NEW_NAME} /" /etc/inetd.conf

# Kick out any shell session that somehow ends up running as UID 0.
RUN printf 'if [ "$(id -u)" = "0" ]; then echo "Permission denied."; exit 1; fi\n' \
        >> /etc/profile \
    && printf 'if [ "$(id -u)" = "0" ]; then echo "Permission denied."; exit 1; fi\n' \
        >> /etc/bash.bashrc

# Remove the package manager and its metadata — nothing should be installed
# at runtime, and stripping it shrinks the attack surface considerably.
RUN rm -rf \
    /usr/bin/apt* /usr/bin/dpkg /usr/bin/dpkg-* \
    /usr/lib/apt  /var/lib/apt  /var/cache/apt \
    /var/lib/dpkg /usr/share/doc /usr/share/man

# Stage 4 — distroless-like final image built from scratch.
# Copying the pre-assembled filesystem in means no build tooling, no package
# manager, and no layer history leaking intermediate secrets.
FROM scratch

COPY --from=runtime-prep / /

EXPOSE 79 2323

# The entrypoint starts the utmp presence daemon and then execs inetd.
CMD ["/entrypoint.sh"]
