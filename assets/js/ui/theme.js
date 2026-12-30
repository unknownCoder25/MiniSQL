export function initTheme(button) {
  const root = document.documentElement;
  const apply = (theme) => {
    root.dataset.theme = theme;
    button.textContent = theme === 'dark' ? 'Light theme' : 'Dark theme';
    try { localStorage.setItem('minisql-theme', theme); } catch { /* storage blocked */ }
  };
  let saved;
  try { saved = localStorage.getItem('minisql-theme'); } catch { /* storage blocked */ }
  apply(saved || 'dark');
  button.addEventListener('click', () => apply(root.dataset.theme === 'dark' ? 'light' : 'dark'));
}
