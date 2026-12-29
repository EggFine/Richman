"""Optional. Run with the full variable Noto Sans SC font as the argument."""
from pathlib import Path
import os
import sys

root = Path(__file__).resolve().parents[1]
engine = Path(os.environ.get("BENGINE_ROOT", root.parent / "bEngine"))
sys.path.insert(0, str(engine / "Tools"))
from SubsetFont import build_subsets

build_subsets(
    root.glob("Source/*.*pp"),
    {"Table.ttf": ("RichmanSans", 735)},
    root / "Assets",
    extra="，。！？、…×—￥「」" + "".join(chr(i) for i in range(0x4E00, 0x9FF0)),
)
