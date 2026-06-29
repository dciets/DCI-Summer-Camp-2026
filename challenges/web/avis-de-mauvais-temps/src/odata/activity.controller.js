'use strict';

const parser = require('odata-v4-parser');
const { ACTIVITY_PROPS, NAMESPACE } = require('./edm');
const { buildPredicate } = require('./filter');
const { applyToResponse } = require('./projection');

const TOP_CAP = 200;
const SKIP_CAP = 10000;

function readOption(parsed, optionType) {
  const opts = (parsed.value && parsed.value.options) || [];
  return opts.find(o => o.type === optionType) || null;
}

function parseSelect(opt) {
  if (!opt) return null;
  const items = (opt.value && opt.value.items) || [];
  const fields = [];
  for (const item of items) {
    const raw = (item.raw || '').trim();
    if (ACTIVITY_PROPS.has(raw)) fields.push(raw);
  }
  return fields.length ? fields : null;
}

function parseExpand(opt) {
  if (!opt) return false;
  const items = (opt.value && opt.value.items) || [];
  for (const item of items) {
    const raw = (item.raw || '').trim();
    if (/^RelatedRemarks(\b|$)/.test(raw)) return true;
  }
  return false;
}

function parseIntOption(opt, fallback, cap) {
  if (!opt) return fallback;
  const rawText = opt.value && opt.value.raw;
  if (!rawText) return fallback;
  const n = parseInt(rawText, 10);
  if (Number.isNaN(n) || n < 0) return fallback;
  return cap != null ? Math.min(n, cap) : n;
}

function isCountTrue(opt) {
  if (!opt) return false;
  const r = opt.value && opt.value.raw;
  return /^true$/i.test(r || '');
}

function project(row, fields) {
  if (!fields) return { ...row };
  const out = {};
  for (const f of fields) out[f] = row[f];
  return out;
}

function buildController({ activities, remarksByActivity }) {
  function navigate(row, navName) {
    if (navName === 'RelatedRemarks') {
      return remarksByActivity.get(row.id) || [];
    }
    return [];
  }

  return function handler(req, res) {
    // Reject anything that looks like a key-path or sub-resource:
    // we only handle the entity set root.
    if (req.path !== '/Activities' && req.path !== '/Activities/') {
      return res.status(404).json({ error: { code: 'NotFound', message: 'No such resource.' } });
    }

    const rawQuery = req.originalUrl.split('?')[1] || '';
    let parsed;
    if (rawQuery.length > 0) {
      try {
        parsed = parser.query(rawQuery);
      } catch (e) {
        return res.status(400).json({
          error: { code: 'BadRequest', message: 'Could not parse OData query: ' + e.message },
        });
      }
    } else {
      parsed = { value: { options: [] } };
    }

    const filterOpt = readOption(parsed, 'Filter');
    const selectOpt = readOption(parsed, 'Select');
    const expandOpt = readOption(parsed, 'Expand');
    const topOpt = readOption(parsed, 'Top');
    const skipOpt = readOption(parsed, 'Skip');
    const countOpt = readOption(parsed, 'InlineCount');

    let predicate = null;
    if (filterOpt) {
      try {
        predicate = buildPredicate(filterOpt, navigate);
      } catch (e) {
        return res.status(400).json({
          error: { code: 'BadRequest', message: 'Filter not supported: ' + e.message },
        });
      }
    }

    let rows = activities;
    if (predicate) {
      try {
        rows = rows.filter(predicate);
      } catch (e) {
        return res.status(400).json({
          error: { code: 'BadRequest', message: 'Filter evaluation failed: ' + e.message },
        });
      }
    }

    const total = rows.length;
    const skip = parseIntOption(skipOpt, 0, SKIP_CAP);
    const top = parseIntOption(topOpt, TOP_CAP, TOP_CAP);
    rows = rows.slice(skip, skip + top);

    const fields = parseSelect(selectOpt);
    const wantExpand = parseExpand(expandOpt);

    const value = rows.map(row => {
      const out = project(row, fields);
      if (wantExpand) {
        const remarks = remarksByActivity.get(row.id) || [];
        out.RelatedRemarks = remarks.map(r => ({ ...r }));
      }
      return out;
    });

    let payload = {
      '@odata.context': `$metadata#Activities`,
      value,
    };
    if (isCountTrue(countOpt)) {
      payload['@odata.count'] = total;
    }

    // VULNERABLE PROJECTION: strips isInternal=true remarks from expanded
    // output, AFTER $filter has already run upstream.
    payload = applyToResponse(payload);

    res.set('OData-Version', '4.0');
    res.set('Content-Type', 'application/json; odata.metadata=minimal; charset=utf-8');
    res.json(payload);
  };
}

module.exports = { buildController };
