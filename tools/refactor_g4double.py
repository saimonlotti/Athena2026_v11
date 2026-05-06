#!/usr/bin/env python3
"""
Refactor script: move all G4double declarations (with initializers) inside
GDMLDetectorConstruction::Construct() into one consolidated block at the
start of the function.

Usage:
  python tools/refactor_g4double.py path/to/GDMLDetectorConstruction.cc

The script makes a backup copy with extension .bak before writing.
"""
import re
import sys
from pathlib import Path

if len(sys.argv) != 2:
    print("Usage: python refactor_g4double.py path/to/GDMLDetectorConstruction.cc")
    sys.exit(1)

p = Path(sys.argv[1])
if not p.exists():
    print("File not found:", p)
    sys.exit(1)

text = p.read_text(encoding='utf-8')

# Find start of Construct() function
m = re.search(r"G4VPhysicalVolume\*\s+GDMLDetectorConstruction::Construct\s*\(\s*\)\s*\{", text)
if not m:
    print("Couldn't find Construct() start")
    sys.exit(1)
start_idx = m.end()

# Find end of function by locating the matching return and final closing brace of the function.
# We'll search for 'return' followed by 'WorldVol_phys' and then the following '}' that ends the function.
mret = re.search(r"return\s+WorldVol_phys\s*;", text[start_idx:])
if not mret:
    print("Couldn't find return WorldVol_phys;")
    sys.exit(1)
ret_pos = start_idx + mret.start()
# Find the closing brace after return
closing_brace = text.find('}', ret_pos)
if closing_brace == -1:
    print("Couldn't find end brace after return")
    sys.exit(1)
end_idx = closing_brace

func_text = text[start_idx:end_idx]

# Regex to find G4double declarations (simple; does not handle multi-declarations on one line)
pattern = re.compile(r'(^[ \t]*)G4double\s+([A-Za-z_][A-Za-z0-9_]*)\s*(=\s*([^;]+))?;', re.MULTILINE)

matches = list(pattern.finditer(func_text))
if not matches:
    print("No G4double declarations found in Construct()")
    sys.exit(0)

# Build ordered list of declarations
decls = []
for mm in matches:
    indent = mm.group(1)
    name = mm.group(2)
    initializer = mm.group(4)  # may be None
    full = mm.group(0)
    decls.append((mm.start(), mm.end(), indent, name, initializer, full))

# Create declaration block preserving original order
decl_block_lines = []
seen = set()
for _, _, indent, name, initializer, _ in decls:
    if name in seen:
        continue
    seen.add(name)
    if initializer:
        decl_block_lines.append(f"  G4double {name} = {initializer.strip()};")
    else:
        decl_block_lines.append(f"  G4double {name};")

decl_block = "\n" + "\n".join(decl_block_lines) + "\n\n"

# Remove original declaration lines from func_text. We'll replace them with empty string to preserve positions.
# To avoid messing indices, iterate from end to start.
func_text_mod = func_text
for start, end, _, name, initializer, full in reversed(decls):
    # Replace the exact span with a single blank line to keep line numbers similar
    func_text_mod = func_text_mod[:start] + '\n' + func_text_mod[end:]

# Insert decl_block right after the opening brace of the function (i.e., at offset 0 of func_text region)
# But keep any immediate comments or material definitions that must be before declarations? We'll insert at top.
func_text_mod = decl_block + func_text_mod.lstrip('\n')

# Compose new file text
new_text = text[:start_idx] + func_text_mod + text[end_idx:]

# Backup
bak = p.with_suffix(p.suffix + '.bak')
bak.write_text(text, encoding='utf-8')
print(f"Backup written to {bak}")

p.write_text(new_text, encoding='utf-8')
print("Refactor applied — all G4double declarations moved into a single block at the start of Construct().")
print("Please build and run tests. Inspect the .bak file if anything looks wrong.")
