"""Shared Chinese subtitle repertoire for generation and build-time font checks."""

CORE_PUNCTUATION = "·°–—‘’“”…‰℃□￥"


def gb2312_level1() -> set[int]:
    result = set()
    for first in range(0xB0, 0xD8):
        for second in range(0xA1, 0xFF):
            try:
                character = bytes((first, second)).decode("gb2312")
            except UnicodeDecodeError:
                continue
            if len(character) != 1:
                raise ValueError("GB2312 level-one entry is not one scalar")
            result.add(ord(character))
    if len(result) != 3755:
        raise ValueError("GB2312 level-one repertoire must have 3755 characters")
    return result


def chinese_subtitle_codepoints() -> set[int]:
    return (gb2312_level1() | set(range(0x20, 0x7F)) | set(range(0x3000, 0x3040)) |
            set(range(0xFF01, 0xFF5F)) |  # Fullwidth forms of printable ASCII.
            {ord(c) for c in CORE_PUNCTUATION})


def check_coverage(actual, required, path):
    missing = required.difference(actual)
    if missing:
        sample = ", ".join(f"U+{c:04X}" for c in sorted(missing)[:12])
        raise ValueError(f"{path}: missing {len(missing)} required subtitle glyphs ({sample})")


if __name__ == "__main__":
    import argparse
    from fontTools.ttLib import TTFont

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("font")
    args = parser.parse_args()
    with TTFont(args.font) as font:
        try:
            check_coverage(font.getBestCmap(), chinese_subtitle_codepoints(), args.font)
        except ValueError as error:
            parser.exit(1, f"{error}\n")
