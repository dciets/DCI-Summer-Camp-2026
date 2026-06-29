FROM node:22-alpine AS build
WORKDIR /app

COPY . /app
RUN npm install --legacy-peer-deps
RUN mkdir -p public && cp package.json public/
RUN npm run build

FROM gcr.io/distroless/nodejs22-debian12
WORKDIR /app

ENV NODE_ENV=production

RUN --mount=from=busybox:musl,src=/bin/,dst=/bin/ chmod 700 /tmp

COPY --from=build /app/.next/standalone /app
COPY --from=build /app/.next/static /app/.next/static
COPY --from=build /app/public /app/public

USER nonroot
CMD [ "server.js" ]
