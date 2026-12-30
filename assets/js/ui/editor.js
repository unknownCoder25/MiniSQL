const KEYWORDS = new Set('select from where insert into values update set delete create table drop alter join inner left right on group by order having limit as and or not null distinct primary key foreign references integer text asc desc count sum avg min max like in between is'.split(' '));
const TOKEN = /(--.*)|('(?:[^'\n]|'')*'?)|(\b\d+(?:\.\d+)?\b)|([A-Za-z_]\w*)/g;

const escapeHtml = (s) => s.replace(/&/g, '&amp;').replace(/</g, '&lt;');
const span = (cls, s) => `<span class="tk-${cls}">${escapeHtml(s)}</span>`;

function highlight(code) {
  let html = '', last = 0;
  for (const m of code.matchAll(TOKEN)) {
    const [token, comment, string, number, word] = m;
    html += escapeHtml(code.slice(last, m.index));
    if (comment) html += span('com', token);
    else if (string) html += span('str', token);
    else if (number) html += span('num', token);
    else html += KEYWORDS.has(word.toLowerCase()) ? span('kw', token) : escapeHtml(token);
    last = m.index + token.length;
  }
  return html + escapeHtml(code.slice(last)) + '\n';
}

export function createEditor({ input, layer, gutter, onRun }) {
  const sync = () => {
    layer.scrollTop = gutter.scrollTop = input.scrollTop;
    layer.scrollLeft = input.scrollLeft;
  };
  const render = () => {
    layer.innerHTML = highlight(input.value);
    gutter.textContent = input.value.split('\n').map((_, i) => i + 1).join('\n') + '\n';
    sync();
  };
  input.addEventListener('input', render);
  input.addEventListener('scroll', sync);
  input.addEventListener('keydown', (e) => {
    if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) {
      e.preventDefault();
      onRun();
    }
  });
  return {
    getValue: () => input.value,
    setValue(value) { input.value = value; render(); },
    focus: () => input.focus(),
  };
}
