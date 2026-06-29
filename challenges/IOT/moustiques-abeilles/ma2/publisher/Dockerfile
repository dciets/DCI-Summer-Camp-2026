FROM eclipse-mosquitto:2

USER root
COPY publish_secure.sh /publish.sh
RUN chmod 755 /publish.sh
USER mosquitto

ENTRYPOINT ["/bin/sh", "/publish.sh"]
