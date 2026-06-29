FROM python:3.12-slim-bookworm

WORKDIR /app

RUN apt-get update && apt-get install -y --no-install-recommends \
    python3-pip \
    python3-dev \
    build-essential \
    nmap \
    curl \
    iputils-ping \
    iproute2 \
    ncat \
    supervisor \
    postgresql-15 \
    sl \
    postgresql-client-15 \
    && sed -i 's/^# *en_US.UTF-8 UTF-8/en_US.UTF-8 UTF-8/' /etc/locale.gen \
    && locale-gen \
    && rm -rf /var/lib/apt/lists/*


COPY db/ /docker-entrypoint-initdb.d/
COPY requirements.txt .
RUN pip install -r requirements.txt
RUN rm requirements.txt

COPY application_server.py .
RUN chown root:root application_server.py \
    && chmod 444 application_server.py

RUN mkdir -p /etc/supervisor/conf.d
COPY supervisord.conf /etc/supervisor/conf.d/supervisord.conf
RUN chown root:root /etc/supervisor/conf.d/supervisord.conf \
    && chmod 600 /etc/supervisor/conf.d/supervisord.conf

COPY entrypoint.sh /entrypoint.sh
RUN chown root:root /entrypoint.sh \
    && chmod 500 /entrypoint.sh

ENTRYPOINT ["/entrypoint.sh"]
CMD ["/usr/bin/supervisord", "-c", "/etc/supervisor/conf.d/supervisord.conf"]
EXPOSE 22
