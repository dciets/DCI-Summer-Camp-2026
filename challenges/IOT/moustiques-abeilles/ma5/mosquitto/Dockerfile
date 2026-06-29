FROM eclipse-mosquitto:2

COPY config/mosquitto.conf /mosquitto/config/mosquitto.conf
COPY --chown=mosquitto:mosquitto config/passwd /mosquitto/config/passwd
RUN chmod 0700 /mosquitto/config/passwd
