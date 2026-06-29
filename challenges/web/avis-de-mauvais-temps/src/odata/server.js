'use strict';

const express = require('express');
const Database = require('better-sqlite3');
const path = require('path');
const { METADATA_XML } = require('./edm');
const activityController = require('./activity.controller');

function loadData(dbPath) {
  const db = new Database(dbPath, { readonly: true, fileMustExist: true });
  const activities = db.prepare(
    'SELECT id, day, time, name, location, capacity, isCancelled FROM activities ORDER BY id'
  ).all().map(row => ({
    ...row,
    isCancelled: !!row.isCancelled,
  }));
  const remarks = db.prepare(
    'SELECT id, activityId, author, content, isInternal FROM remarks ORDER BY id'
  ).all().map(row => ({
    ...row,
    isInternal: !!row.isInternal,
  }));
  db.close();
  const remarksByActivity = new Map();
  for (const r of remarks) {
    if (!remarksByActivity.has(r.activityId)) {
      remarksByActivity.set(r.activityId, []);
    }
    remarksByActivity.get(r.activityId).push(r);
  }
  return { activities, remarksByActivity };
}

function buildRouter(dbPath) {
  const data = loadData(dbPath);
  const handleActivities = activityController.buildController(data);

  const router = express.Router();

  router.get(/^\/\$metadata\/?$/, (req, res) => {
    res.set('OData-Version', '4.0');
    res.set('Content-Type', 'application/xml; charset=utf-8');
    res.send(METADATA_XML);
  });

  router.get('/', (req, res) => {
    res.set('OData-Version', '4.0');
    res.json({
      '@odata.context': '$metadata',
      value: [
        { name: 'Activities', kind: 'EntitySet', url: 'Activities' },
        { name: 'Remarks', kind: 'EntitySet', url: 'Remarks' },
      ],
    });
  });

  // Direct access to Remarks is intentionally locked down — staff use the
  // navigation off Activities instead.
  router.all(/^\/Remarks(\/.*)?$/, (req, res) => {
    res.status(403).json({
      error: {
        code: 'Forbidden',
        message: 'Direct access to Remarks is restricted. Staff fetch remarks through the related Activity.',
      },
    });
  });

  router.get(/^\/Activities(\/.*)?$/, handleActivities);

  router.all('*', (req, res) => {
    res.status(404).json({
      error: { code: 'NotFound', message: 'No such resource: ' + req.path },
    });
  });

  return router;
}

module.exports = { buildRouter };
