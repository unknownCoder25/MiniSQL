// Table and column names come from local mock data. Escape them once real user data exists.
export function createSidebar(root, database, onSelect) {
  const tables = Object.entries(database.tables).map(([name, { columns }]) => `
    <details data-table="${name}">
      <summary>${name}</summary>
      <ul class="columns">
        ${columns.map((c) => `<li>${c.name} <span>${c.type} ${c.key}</span></li>`).join('')}
      </ul>
    </details>`).join('');

  root.innerHTML = `<details open><summary>${database.name}</summary>
    <details open><summary>Tables</summary>${tables}</details></details>`;

  root.addEventListener('click', (e) => {
    const summary = e.target.closest('[data-table] > summary');
    if (!summary) return; // <details> handles expand/collapse itself
    root.querySelector('.selected')?.classList.remove('selected');
    summary.classList.add('selected');
    onSelect(summary.parentElement.dataset.table);
  });
}
