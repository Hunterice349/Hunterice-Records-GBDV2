from pathlib import Path

source = Path("Source/PluginEditor.cpp").read_text(encoding="utf-8")

constructor_end = source.find("void HuntericeGPEditor::paint")
resized_start = source.find("void HuntericeGPEditor::resized()")
if constructor_end < 0 or resized_start < constructor_end:
    raise SystemExit("Could not locate editor constructor and resized()")

constructor = source[:constructor_end]
resized = source[resized_start:]

visible = constructor.rfind("compactScreen->setVisible (true);")
layout_after_creation = constructor.find("resized();", visible)
if visible < 0 or layout_after_creation < 0:
    raise SystemExit("Compact editor must run a final layout after constructing its child")

bounds = resized.find("compactScreen->setBounds")
guard = resized.rfind("if (compactScreen != nullptr)", 0, bounds)
if bounds < 0 or guard < 0:
    raise SystemExit("resized() must guard compactScreen before dereferencing it")

print("Compact editor lifecycle checks passed.")
