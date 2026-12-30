# MiniSQL
Browser-based SQL playground. Current stage: frontend with **mock execution** (no SQL engine yet).

## Run
ES modules do not load from `file://`, so serve the folder:

    python -m http.server 8000

Then open http://localhost:8000 (VS Code Live Server also works).

## Structure
- `assets/js/main.js`: wires the modules together
- `assets/js/ui/`: editor, sidebar, results tabs, theme
- `assets/js/services/mockExecutor.js`: placeholder execution
- `assets/js/data/mockDatabase.js`: sample tables
- `assets/css/`: layout and themes (`style.css`), editor (`editor.css`)

## Adding the real engine
Create `services/engine/` (lexer, parser, executor) exporting `execute(sql)` with the same
result shape `{ ok, message, columns, rows }`, then change one import in `main.js`.
