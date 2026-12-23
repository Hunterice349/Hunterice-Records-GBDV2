#!/usr/bin/env python3
"""Guard the legacy APVTS IDs used by DAW automation and saved plugin states."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Source" / "PluginProcessor.cpp"
BASELINE = ROOT / "tests" / "apvts_parameter_ids.txt"

text = SOURCE.read_text(encoding="utf-8")
start = text.find("ParameterLayout HuntericeGPProcessor::createParameterLayout()")
if start < 0:
    print("ERROR: createParameterLayout() was not found", file=sys.stderr)
    raise SystemExit(2)
end = text.find("\n}\n", start)
if end < 0:
    print("ERROR: createParameterLayout() end was not found", file=sys.stderr)
    raise SystemExit(2)
layout = text[start:end]
ids = re.findall(
    r'layout\\.add\\s*\\(\\s*std::make_unique<juce::AudioParameter(?:Float|Bool|Int)>\\s*\\(\\s*"([^"]+)"',
    layout,
)
expected = [line.strip() for line in BASELINE.read_text(encoding="utf-8").splitlines()
            if line.strip() and not line.lstrip().startswith("#")]
duplicates = sorted({item for item in ids if ids.count(item) > 1})
missing = sorted(set(expected) - set(ids))
added = sorted(set(ids) - set(expected))
if duplicates or missing or added:
    if duplicates:
        print("Duplicate APVTS IDs: " + ", ".join(duplicates), file=sys.stderr)
    if missing:
        print("Removed/renamed APVTS IDs: " + ", ".join(missing), file=sys.stderr)
    if added:
        print("New APVTS IDs (review and update baseline intentionally): " + ", ".join(added), file=sys.stderr)
    raise SystemExit(1)
print(f"APVTS compatibility check passed: {len(ids)} unique legacy IDs preserved.")
