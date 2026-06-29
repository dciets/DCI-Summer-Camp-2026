FROM redpandadata/redpanda:v24.1.11

COPY redpanda.yaml.tmpl /etc/redpanda/redpanda.yaml.tmpl
COPY entrypoint.sh /entrypoint.sh

ENTRYPOINT ["/entrypoint.sh"]
