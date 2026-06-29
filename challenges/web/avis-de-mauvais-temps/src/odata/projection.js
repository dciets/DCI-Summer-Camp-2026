'use strict';

function stripInternal(entity) {
  if (entity && Array.isArray(entity.RelatedRemarks)) {
    entity.RelatedRemarks = entity.RelatedRemarks.filter(r => r && r.isInternal === false);
    for (const r of entity.RelatedRemarks) {
      delete r.isInternal;
    }
  }
  return entity;
}

function applyToResponse(payload) {
  if (payload && Array.isArray(payload.value)) {
    payload.value = payload.value.map(stripInternal);
  } else if (payload && payload.value === undefined) {
    return stripInternal(payload);
  }
  return payload;
}

module.exports = { applyToResponse };
