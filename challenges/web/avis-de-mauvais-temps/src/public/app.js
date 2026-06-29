(function () {
  'use strict';

  const ENDPOINT = '/api/v1/Activities?$select=id,day,time,name,location,capacity,isCancelled&$top=200';

  const ORDER = ['Lundi', 'Mardi', 'Mercredi', 'Jeudi', 'Vendredi'];

  function compareActivities(a, b) {
    const da = ORDER.indexOf(a.day);
    const db = ORDER.indexOf(b.day);
    if (da !== db) return da - db;
    return (a.time || '').localeCompare(b.time || '');
  }

  function render(activities) {
    const root = document.getElementById('schedule');
    root.innerHTML = '';
    root.setAttribute('aria-busy', 'false');

    const visible = activities
      .filter((a) => !a.isCancelled)
      .sort(compareActivities);

    const byDay = new Map();
    for (const a of visible) {
      if (!byDay.has(a.day)) byDay.set(a.day, []);
      byDay.get(a.day).push(a);
    }

    for (const [day, rows] of byDay) {
      const section = document.createElement('section');
      section.className = 'day';
      const h2 = document.createElement('h2');
      h2.textContent = day;
      section.appendChild(h2);

      const table = document.createElement('table');
      table.innerHTML =
        '<thead><tr><th>Heure</th><th>Activité</th><th>Lieu</th><th>Places</th></tr></thead>';
      const tbody = document.createElement('tbody');
      for (const a of rows) {
        const tr = document.createElement('tr');
        tr.innerHTML =
          '<td>' + escapeHtml(a.time) + '</td>' +
          '<td>' + escapeHtml(a.name) + '</td>' +
          '<td>' + escapeHtml(a.location) + '</td>' +
          '<td>' + a.capacity + '</td>';
        tbody.appendChild(tr);
      }
      table.appendChild(tbody);
      section.appendChild(table);
      root.appendChild(section);
    }
  }

  function escapeHtml(s) {
    return String(s || '').replace(/[&<>"']/g, (c) => ({
      '&': '&amp;',
      '<': '&lt;',
      '>': '&gt;',
      '"': '&quot;',
      "'": '&#39;',
    }[c]));
  }

  fetch(ENDPOINT, { headers: { Accept: 'application/json' } })
    .then((r) => r.json())
    .then((p) => render(p.value || []))
    .catch((err) => {
      const root = document.getElementById('schedule');
      root.innerHTML =
        '<div class="error">Impossible de charger l\'horaire : ' + escapeHtml(err.message) + '</div>';
    });
})();
