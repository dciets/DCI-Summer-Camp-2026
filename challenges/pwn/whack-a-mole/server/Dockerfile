# Build + run the CTF validation server. Uniform build context = server/ (the
# shared engine lives at server/engine/, so the whole project is self-contained):
#   docker build -t whack -f server/Dockerfile server
#
# Flag and Security__HmacKey are baked into the image from server/.env (create
# it from server/.env.example before building). The entrypoint exports them at
# startup; no `-e` flags are needed at `docker run` time.

FROM mcr.microsoft.com/dotnet/sdk:8.0 AS build
WORKDIR /src
# Restore first (better layer caching), then build. engine/ is part of this
# context, so the Server -> WhackEngine project reference resolves locally.
COPY Server.csproj ./
COPY engine/WhackEngine.csproj engine/
RUN dotnet restore Server.csproj
COPY . ./
RUN dotnet publish Server.csproj -c Release -o /app --no-restore

FROM mcr.microsoft.com/dotnet/aspnet:8.0 AS runtime
WORKDIR /app
COPY --from=build /app ./
# Bake in the build-time config artifact. .env is REQUIRED — this COPY (and
# therefore the build) fails if it is missing. Create it first with
# `cp .env.example .env`. The entrypoint exports it at startup, overriding
# appsettings.json.
COPY .env ./
COPY docker-entrypoint.sh ./
RUN chmod +x docker-entrypoint.sh
# Kestrel listens on 8080 inside the container.
ENV ASPNETCORE_URLS=http://+:19933
EXPOSE 19933
# Load the baked .env, then start the application
ENTRYPOINT ["/app/docker-entrypoint.sh", "dotnet", "WhackServer.dll"]
