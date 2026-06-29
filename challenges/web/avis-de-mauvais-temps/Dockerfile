# avis-de-mauvais-temps — OData injection web challenge.
# Single-image, read-only at runtime, no volumes.

FROM node:20-alpine

WORKDIR /app

COPY src/package.json src/package-lock.json ./
RUN npm ci --omit=dev

COPY src/ ./

# Build the read-only SQLite database from the seed at image-build time,
# then drop the seed + sqlite CLI so neither ships in the running image.
RUN apk add --no-cache --virtual .build-deps sqlite \
 && sh db/build-db.sh \
 && rm db/seed.sql db/build-db.sh \
 && apk del .build-deps

EXPOSE 8080
USER node

CMD ["node", "index.js"]
