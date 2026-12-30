import { database } from './data/mockDatabase.js';
import { execute } from './services/mockExecutor.js';
import { createEditor } from './ui/editor.js';
import { createSidebar } from './ui/sidebar.js';
import { createResults } from './ui/results.js';
import { initTheme } from './ui/theme.js';

const $ = (id) => document.getElementById(id);
const results = createResults(document);
const runButton = $('run-btn');

async function run() {
  if (runButton.disabled) return;
  runButton.disabled = true;
  try {
    results.showResult(await execute(editor.getValue()));
  } catch (error) {
    results.showResult({ ok: false, message: error.message, columns: [], rows: [] });
  } finally {
    runButton.disabled = false;
  }
}

const editor = createEditor({ input: $('sql'), layer: $('highlight'), gutter: $('gutter'), onRun: run });

createSidebar($('tree'), database, (name) => {
  editor.setValue(`SELECT * FROM ${name};`);
  results.showSchema(name, database.tables[name]);
});

runButton.addEventListener('click', run);
$('clear-btn').addEventListener('click', () => { editor.setValue(''); editor.focus(); });
initTheme($('theme-btn'));
$('db-name').textContent = database.name;
editor.setValue('-- Press Ctrl + Enter to run\nSELECT * FROM Students;');
