# RedPanda Access Control Lists

Ce dossier contient des utilitaires pour gérer les permissions de la stack Redpanda.

## Créer une nouvelle police

```yml
user: my-policy
policies:
    - resource: topic:camp.iot.status
      operation: READ

```