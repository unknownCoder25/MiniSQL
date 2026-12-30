// MOCK ONLY: this is not a SQL parser. Replace this module with the real engine.
// Contract: execute(sql) -> Promise<{ ok, message, columns, rows }>
import { database } from '../data/mockDatabase.js';

const fail = (message) => ({ ok: false, message, columns: [], rows: [] });

export async function execute(sql) {
  const text = sql.replace(/--.*$/gm, '').trim();
  if (!text) return fail('The editor is empty. Write a query first.');
  if (!/^select\b/i.test(text)) return fail('Mock mode only simulates SELECT queries.');

  const requested = text.match(/\bfrom\s+([a-z_]\w*)/i)?.[1];
  if (!requested) return fail('Add a FROM clause, e.g. SELECT * FROM Students;');

  const name = Object.keys(database.tables).find((t) => t.toLowerCase() === requested.toLowerCase());
  if (!name) return fail(`Table "${requested}" does not exist.`);

  const { columns, rows } = database.tables[name];
  return {
    ok: true,
    message: `Mock success: returned all ${rows.length} rows of ${name}. Column lists, WHERE and other clauses are ignored.`,
    columns: columns.map((c) => c.name),
    rows,
  };
}
