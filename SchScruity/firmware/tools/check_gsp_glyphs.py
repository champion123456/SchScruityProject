"""Run the selected GSP compiler, promoting missing glyph diagnostics to errors."""

from itertools import takewhile
import re
import subprocess
import sys
from pathlib import Path

from check_scene_assets import check_assets


def main(arguments):
    split = arguments.index("--")
    compiler = arguments[:split]
    options = arguments[split + 1:]
    command = compiler + options
    if options[:1] != ["compile"]:
        return subprocess.call(command)
    scenes = takewhile(lambda arg: not arg.startswith("-"), options[1:])
    try:
        check_assets(scene for scene in scenes if Path(scene).suffix.lower() == ".json")
    except ValueError as error:
        print(error, file=sys.stderr)
        return 1
    result = subprocess.run(command, stderr=subprocess.PIPE)
    sys.stderr.buffer.write(result.stderr)
    if result.returncode:
        return result.returncode
    if re.search(rb'"code"\s*:\s*"GSPC-RS-(?:TEXT|FONT)-MISSING"', result.stderr):
        output = Path(options[options.index("-o") + 1])
        output.unlink(missing_ok=True)
        print(f"error: {output.name}: required GSP glyphs are missing (see codepoints above)",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
