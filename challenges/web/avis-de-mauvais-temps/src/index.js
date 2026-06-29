'use strict';

const path = require('path');
const express = require('express');
const { buildRouter } = require('./odata/server');

const PORT = parseInt(process.env.PORT, 10) || 8080;
const HOST = process.env.HOST || '0.0.0.0';
const DB_PATH = process.env.DB_PATH || path.join(__dirname, 'db', 'schedule.sqlite');

const URL_LIMIT = 8 * 1024;

const app = express();
app.disable('x-powered-by');
app.disable('etag');

app.use((req, res, next) => {
  if ((req.originalUrl || '').length > URL_LIMIT) {
    return res.status(414).type('text/plain').send('URI Too Long');
  }
  next();
});

app.use((req, res, next) => {
  const t = Date.now();
  res.on('finish', () => {
    process.stdout.write(`${req.method} ${req.path} ${res.statusCode} ${Date.now() - t}ms\n`);
  });
  next();
});

app.use('/api/v1', buildRouter(DB_PATH));

app.use(express.static(path.join(__dirname, 'public'), {
  index: 'index.html',
  fallthrough: true,
  maxAge: 0,
}));

app.get('/', (req, res) => {
  res.sendFile(path.join(__dirname, 'public', 'index.html'));
});

app.use((req, res) => {
  res.status(404).type('text/plain').send('Not Found');
});

app.listen(PORT, HOST, () => {
  process.stdout.write(`avis-de-mauvais-temps listening on ${HOST}:${PORT}\n`);
});
