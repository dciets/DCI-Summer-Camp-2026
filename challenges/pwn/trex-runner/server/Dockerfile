# Server image. The WASM core (src/wasm/game_core.{js,wasm}) is committed, so no
# emscripten toolchain is needed at build time — just compile TS and run.
FROM node:20-slim AS build
WORKDIR /app
COPY package.json package-lock.json* ./
RUN npm install
COPY tsconfig.json ./
COPY src ./src
RUN npm run build

FROM node:20-slim
WORKDIR /app
ENV NODE_ENV=production
COPY package.json package-lock.json* ./
RUN npm install --omit=dev
COPY --from=build /app/dist ./dist
# Bake in the build-time config artifact. `.env` is REQUIRED — this COPY (and
# therefore the build) fails if it is missing. Create it first with
# `cp .env.example .env`. The entrypoint exports it at startup.
COPY .env ./
COPY docker-entrypoint.sh ./
RUN chmod +x docker-entrypoint.sh

EXPOSE 19932

# Load the baked .env, then start the application
ENTRYPOINT ["/app/docker-entrypoint.sh"]
CMD ["node", "dist/index.js"]
