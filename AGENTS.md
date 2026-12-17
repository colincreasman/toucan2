# Agent guide

## Keymap row/column terminology

Use these terms when Colin describes keymap or combo changes.

- Each half has a 3x5 alpha grid with 0-indexed columns 0-4 and rows 0-2.
- **Columns:** col 0 is the innermost column, next to the thumbs; col 4 is the
  outermost pinky column. The right half counts left to right; the left half
  counts right to left. Moving a column **forward** increments its label
  (outward); moving **backward** decrements it (inward).
- **Rows:** row 0 is the bottom row, nearest the thumbs; row 1 is the home row;
  row 2 is the top row. Moving **up** increments the row; moving **down**
  decrements it.
- A "col 0+1" combo spans those two adjacent columns in one row. On row 0,
  that's left `V+B` and right `N+M`. Moving it forward 1 makes it col 1+2:
  left `C+V`, right `M+,`.

Each cell lists the row 2 / row 1 / row 0 key.

| | Col 0 (inner) | Col 1 | Col 2 | Col 3 | Col 4 (outer) |
|---|---|---|---|---|---|
| **Left** | T / G / B | R / F / V | E / D / C | W / S / X | Q / A / Z |
| **Right** | Y / H / N | U / J / M | I / K / , | O / L / . | P / \ / / |

### Toucan2 key positions

Combos and bindings live in `config/toucan.keymap` and
`boards/shields/toucan/toucan.keymap`; keep both copies identical.

- The matrix has 12 positions per row. Positions 0/11, 12/23 and 24/35 are the
  unused outer columns and are not part of the 3x5 grid.
- Row bases: row 2 = 0, row 1 = 12, row 0 = 24.
- Left col `c` = row base + (5 - c); right col `c` = row base + 6 + c.
- Thumbs are positions 36-41.
