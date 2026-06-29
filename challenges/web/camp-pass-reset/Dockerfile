ARG RUBY_BASE_IMAGE=ruby:3.3-slim

FROM ${RUBY_BASE_IMAGE} AS builder

WORKDIR /app

RUN apt-get update \
	&& apt-get install -y --no-install-recommends build-essential libsqlite3-dev libyaml-dev \
	&& rm -rf /var/lib/apt/lists/*

COPY src/Gemfile src/Gemfile.lock ./
RUN bundle config set without "development test" \
	&& bundle install --jobs 4 --retry 3

FROM ${RUBY_BASE_IMAGE}

WORKDIR /app

RUN apt-get update \
	&& apt-get install -y --no-install-recommends libsqlite3-0 libyaml-0-2 \
	&& rm -rf /var/lib/apt/lists/*

COPY --from=builder /usr/local/bundle /usr/local/bundle
COPY src/ ./
RUN cp ./app/assets/stylesheets/application.css ./public/application.css
RUN chmod +x ./bin/docker-entrypoint

ENV RAILS_ENV=production
ENV RAILS_SERVE_STATIC_FILES=true
ENV RAILS_MAX_THREADS=1
ENV FLAG=DCI{r4ck4tt4k3d_36f76ff36eacd0d43f8f}

EXPOSE 3000

ENTRYPOINT ["./bin/docker-entrypoint"]
CMD ["bundle", "exec", "rails", "server", "-b", "0.0.0.0", "-p", "3000"]
