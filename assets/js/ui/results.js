const escapeHtml = (v) => String(v).replace(/&/g, '&amp;').replace(/</g, '&lt;');

const table = (headers, rows) => `<table>
  <thead><tr>${headers.map((h) => `<th>${escapeHtml(h)}</th>`).join('')}</tr></thead>
  <tbody>${rows.map((r) => `<tr>${r.map((v) => `<td>${escapeHtml(v ?? 'NULL')}</td>`).join('')}</tr>`).join('')}</tbody>
</table>`;

export function createResults(doc) {
  const tabs = [...doc.querySelectorAll('[role="tab"]')];
  const $ = (id) => doc.getElementById(id);

  const showTab = (id) => tabs.forEach((tab) => {
    const active = tab.dataset.tab === id;
    tab.setAttribute('aria-selected', active);
    $(tab.dataset.tab).hidden = !active;
  });
  tabs.forEach((tab) => tab.addEventListener('click', () => showTab(tab.dataset.tab)));

  return {
    showResult({ ok, message, columns, rows }) {
      $('results').innerHTML = ok
        ? `${table(columns, rows)}<p>${rows.length} rows (mock data)</p>`
        : '<p class="error">Query failed. See Messages.</p>';
      const item = doc.createElement('li');
      item.className = ok ? 'success' : 'error';
      item.textContent = `[${new Date().toLocaleTimeString()}] ${message}`;
      $('log').prepend(item);
      showTab(ok ? 'results' : 'messages');
    },
    showSchema(name, { columns }) {
      $('schema').innerHTML = `<h2>${escapeHtml(name)}</h2>` +
        table(['Column', 'Type', 'Key'], columns.map((c) => [c.name, c.type, c.key]));
    },
  };
}
