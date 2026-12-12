#!/usr/bin/env python3
"""Build HAP RGB565 display assets on the host.

The tool has five deterministic build-time commands:

- bundle: validate an RGB565 asset directory and generate C/H;
- convert: convert PNG/JPEG/GIF artwork to RGB565 frames and manifest.json;
- convert-and-bundle: perform both steps for the Product CMake image entry.
- emote-icon: convert a static PNG/JPEG image to an ESP Emote RGB565A8 icon.
- emote-eaf-key: make opaque black palette entries transparent in EAF.

Only the image commands require Pillow. The raw bundle command intentionally
uses the Python standard library only.
"""

from __future__ import annotations

import argparse
import json
import re
import struct
from pathlib import Path
from typing import Any


SUPPORTED_FORMATS = {"PNG", "JPEG", "GIF"}
ANCHORS = {
    "top-left": (0.0, 0.0),
    "top": (0.5, 0.0),
    "top-right": (1.0, 0.0),
    "left": (0.0, 0.5),
    "center": (0.5, 0.5),
    "right": (1.0, 0.5),
    "bottom-left": (0.0, 1.0),
    "bottom": (0.5, 1.0),
    "bottom-right": (1.0, 1.0),
}
RESAMPLING_NAMES = ("nearest", "bilinear", "bicubic", "lanczos")
GENERATED_FRAME_PATTERN = re.compile(r"frame-[0-9]{4}\.rgb565")
C_SYMBOL_PATTERN = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")


def positive_int(value: str) -> int:
    parsed = int(value)
    if parsed <= 0 or parsed >= 0xFFFFFFFF:
        raise argparse.ArgumentTypeError("value must be in range 1..4294967294")
    return parsed


def nonnegative_int(value: str) -> int:
    parsed = int(value)
    if parsed < 0 or parsed >= 0xFFFFFFFF:
        raise argparse.ArgumentTypeError("value must be in range 0..4294967294")
    return parsed


def parse_background(value: str) -> tuple[int, int, int]:
    normalized = value.removeprefix("#")
    if re.fullmatch(r"[0-9A-Fa-f]{6}", normalized) is None:
        raise argparse.ArgumentTypeError(
            "background must be a six-digit RGB color such as 000000"
        )
    return tuple(
        int(normalized[index : index + 2], 16) for index in range(0, 6, 2)
    )


def add_bundle_arguments(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--input-dir", required=True, type=Path)
    parser.add_argument("--output-c", required=True, type=Path)
    parser.add_argument("--output-h", required=True, type=Path)
    parser.add_argument("--symbol", required=True)


def add_convert_arguments(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--input", required=True, type=Path)
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--asset-name", required=True)
    parser.add_argument("--width", required=True, type=positive_int)
    parser.add_argument("--height", required=True, type=positive_int)
    parser.add_argument(
        "--fit",
        choices=("stretch", "contain", "cover"),
        default="contain",
    )
    parser.add_argument(
        "--anchor",
        choices=tuple(ANCHORS),
        default="center",
    )
    parser.add_argument(
        "--background",
        type=parse_background,
        default=parse_background("000000"),
        metavar="RRGGBB",
    )
    parser.add_argument(
        "--resample",
        choices=RESAMPLING_NAMES,
        default="lanczos",
    )
    parser.add_argument(
        "--duration-ms",
        type=nonnegative_int,
        help="override every source frame duration",
    )
    parser.add_argument(
        "--loop",
        choices=("auto", "true", "false"),
        default="auto",
        help="auto preserves infinite GIF looping; finite repeats need an override",
    )


def add_emote_icon_arguments(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--input", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--width", required=True, type=positive_int)
    parser.add_argument("--height", required=True, type=positive_int)
    parser.add_argument(
        "--fit",
        choices=("stretch", "contain", "cover"),
        default="contain",
    )
    parser.add_argument(
        "--anchor",
        choices=tuple(ANCHORS),
        default="center",
    )
    parser.add_argument(
        "--resample",
        choices=RESAMPLING_NAMES,
        default="lanczos",
    )
    parser.add_argument(
        "--swap-color-bytes",
        required=True,
        choices=(0, 1),
        type=int,
        help="match the selected Display Board Build Profile",
    )


def add_emote_eaf_key_arguments(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--directory", required=True, type=Path)
    parser.add_argument("--output-stamp", required=True, type=Path)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Convert and bundle HAP RGB565 display assets."
    )
    commands = parser.add_subparsers(dest="command", required=True)

    bundle_parser = commands.add_parser(
        "bundle", help="generate C/H from RGB565 frames and manifest.json"
    )
    add_bundle_arguments(bundle_parser)

    convert_parser = commands.add_parser(
        "convert", help="convert PNG/JPEG/GIF to RGB565 frames and manifest.json"
    )
    add_convert_arguments(convert_parser)

    combined_parser = commands.add_parser(
        "convert-and-bundle",
        help="convert an image and generate the corresponding C/H bundle",
    )
    add_convert_arguments(combined_parser)
    combined_parser.add_argument("--output-c", required=True, type=Path)
    combined_parser.add_argument("--output-h", required=True, type=Path)
    combined_parser.add_argument("--symbol", required=True)

    emote_icon_parser = commands.add_parser(
        "emote-icon",
        help="convert a static image to an ESP Emote RGB565A8 icon",
    )
    add_emote_icon_arguments(emote_icon_parser)
    emote_eaf_key_parser = commands.add_parser(
        "emote-eaf-key",
        help="make opaque black palette entries transparent in ESP Emote EAF files",
    )
    add_emote_eaf_key_arguments(emote_eaf_key_parser)
    return parser.parse_args()


def require_uint32(value: object, field: str, allow_zero: bool = False) -> int:
    if not isinstance(value, int) or isinstance(value, bool):
        raise ValueError(f"{field} must be an integer")
    if value < (0 if allow_zero else 1) or value >= 0xFFFFFFFF:
        raise ValueError(f"{field} is outside the supported uint32 range")
    return value


def load_manifest(input_dir: Path) -> dict[str, object]:
    manifest_path = input_dir / "manifest.json"
    if not input_dir.is_dir() or input_dir.is_symlink():
        raise ValueError("input directory must be a regular directory")
    if not manifest_path.is_file() or manifest_path.is_symlink():
        raise ValueError("input directory must contain a regular manifest.json")
    with manifest_path.open("r", encoding="utf-8") as handle:
        value = json.load(handle)
    if not isinstance(value, dict):
        raise ValueError("manifest root must be an object")
    return value


def read_frame(input_dir: Path, filename: object, expected_bytes: int) -> bytes:
    if not isinstance(filename, str) or not filename:
        raise ValueError("frame file must be a non-empty string")
    relative = Path(filename)
    if relative.is_absolute() or relative.name != filename:
        raise ValueError("frame files must be direct children of the asset folder")
    frame_path = input_dir / relative
    if not frame_path.is_file() or frame_path.is_symlink():
        raise ValueError(f"frame is not a regular file: {filename}")
    content = frame_path.read_bytes()
    if len(content) != expected_bytes:
        raise ValueError(
            f"{filename} has {len(content)} bytes; expected {expected_bytes}"
        )
    return content


def c_words(content: bytes) -> str:
    words = [
        int.from_bytes(content[index : index + 2], "little")
        for index in range(0, len(content), 2)
    ]
    rows = []
    for index in range(0, len(words), 12):
        rows.append(
            "    "
            + ", ".join(
                f"UINT16_C(0x{word:04X})" for word in words[index : index + 12]
            )
        )
    return ",\n".join(rows)


def write_text_atomic(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(f".{path.name}.tmp")
    temporary.write_text(content, encoding="utf-8")
    temporary.replace(path)


def generate_raw_asset_bundle(
    input_dir: Path, output_c: Path, output_h: Path, symbol: str
) -> None:
    if C_SYMBOL_PATTERN.fullmatch(symbol) is None:
        raise ValueError("symbol must be a valid C identifier")
    manifest = load_manifest(input_dir)
    asset_name = manifest.get("asset_name")
    if not isinstance(asset_name, str) or not asset_name or len(asset_name) > 95:
        raise ValueError("asset_name must contain 1..95 characters")
    width = require_uint32(manifest.get("width"), "width")
    height = require_uint32(manifest.get("height"), "height")
    loop_value = manifest.get("loop", False)
    if not isinstance(loop_value, bool):
        raise ValueError("loop must be boolean")
    frames_value = manifest.get("frames")
    if not isinstance(frames_value, list) or not frames_value:
        raise ValueError("frames must be a non-empty array")
    expected_bytes = width * height * 2
    frames: list[tuple[bytes, int]] = []
    for index, frame_value in enumerate(frames_value):
        if not isinstance(frame_value, dict):
            raise ValueError(f"frames[{index}] must be an object")
        duration_ms = require_uint32(
            frame_value.get("duration_ms"),
            f"frames[{index}].duration_ms",
            allow_zero=True,
        )
        is_last = index + 1 == len(frames_value)
        if (not is_last or loop_value) and duration_ms == 0:
            raise ValueError("every advancing frame must have duration_ms > 0")
        frames.append(
            (
                read_frame(
                    input_dir, frame_value.get("file"), expected_bytes
                ),
                duration_ms,
            )
        )

    guard = f"{symbol.upper()}_H"
    source_lines = [
        "#include <stdint.h>",
        "",
        f'#include "{output_h.name}"',
        "",
    ]
    for index, (content, _) in enumerate(frames):
        source_lines.extend(
            [
                f"static const uint16_t {symbol}_pixels_{index}[] = {{",
                c_words(content),
                "};",
                "",
            ]
        )
    source_lines.append(
        f"static const hap_display_asset_frame_t {symbol}_frames[] = {{"
    )
    for index, (_, duration_ms) in enumerate(frames):
        source_lines.append(
            "    HAP_DISPLAY_ASSET_FRAME_INITIALIZER("
            f"UINT32_C({width}), UINT32_C({height}), "
            f"{symbol}_pixels_{index}, sizeof({symbol}_pixels_{index}), "
            f"UINT32_C({duration_ms})),"
        )
    source_lines.extend(
        [
            "};",
            "",
            f"const hap_display_asset_mapping_t {symbol} =",
            "    HAP_DISPLAY_ASSET_MAPPING_INITIALIZER(",
            f'        "{asset_name}", {symbol}_frames,',
            f"        UINT32_C({len(frames)}), "
            f"UINT32_C({1 if loop_value else 0}));",
            "",
        ]
    )
    header_lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        "#include <hap_bootstrap/output/display/display.h>",
        "",
        f"extern const hap_display_asset_mapping_t {symbol};",
        "",
        f"#endif /* {guard} */",
        "",
    ]
    write_text_atomic(output_c, "\n".join(source_lines))
    write_text_atomic(output_h, "\n".join(header_lines))


def anchored_offset(
    available_x: int, available_y: int, anchor: str
) -> tuple[int, int]:
    anchor_x, anchor_y = ANCHORS[anchor]
    return round(available_x * anchor_x), round(available_y * anchor_y)


def render_frame(
    source: Any,
    width: int,
    height: int,
    fit: str,
    anchor: str,
    background: tuple[int, int, int],
    resample: str,
    image_module: Any,
    image_ops: Any,
) -> Any:
    resampling = {
        "nearest": image_module.Resampling.NEAREST,
        "bilinear": image_module.Resampling.BILINEAR,
        "bicubic": image_module.Resampling.BICUBIC,
        "lanczos": image_module.Resampling.LANCZOS,
    }
    image = image_ops.exif_transpose(source).convert("RGBA")
    method = resampling[resample]
    if fit == "stretch":
        transformed = image.resize((width, height), method)
    elif fit == "contain":
        scale = min(width / image.width, height / image.height)
        resized_size = (
            max(1, round(image.width * scale)),
            max(1, round(image.height * scale)),
        )
        resized = image.resize(resized_size, method)
        transformed = image_module.new(
            "RGBA", (width, height), (*background, 255)
        )
        offset = anchored_offset(
            width - resized.width, height - resized.height, anchor
        )
        transformed.alpha_composite(resized, offset)
    else:
        scale = max(width / image.width, height / image.height)
        resized_size = (
            max(width, round(image.width * scale)),
            max(height, round(image.height * scale)),
        )
        resized = image.resize(resized_size, method)
        offset = anchored_offset(
            resized.width - width, resized.height - height, anchor
        )
        transformed = resized.crop(
            (offset[0], offset[1], offset[0] + width, offset[1] + height)
        )

    flattened = image_module.new(
        "RGBA", (width, height), (*background, 255)
    )
    flattened.alpha_composite(transformed)
    return flattened.convert("RGB")


def rgb565_bytes(image: Any) -> bytes:
    output = bytearray(image.width * image.height * 2)
    pixels = image.tobytes()
    offset = 0
    for index in range(0, len(pixels), 3):
        red, green, blue = pixels[index : index + 3]
        word = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3)
        struct.pack_into("<H", output, offset, word)
        offset += 2
    return bytes(output)


def render_rgba_frame(
    source: Any,
    width: int,
    height: int,
    fit: str,
    anchor: str,
    resample: str,
    image_module: Any,
    image_ops: Any,
) -> Any:
    resampling = {
        "nearest": image_module.Resampling.NEAREST,
        "bilinear": image_module.Resampling.BILINEAR,
        "bicubic": image_module.Resampling.BICUBIC,
        "lanczos": image_module.Resampling.LANCZOS,
    }
    image = image_ops.exif_transpose(source).convert("RGBA")
    method = resampling[resample]
    if fit == "stretch":
        return image.resize((width, height), method)
    if fit == "contain":
        scale = min(width / image.width, height / image.height)
        resized_size = (
            max(1, round(image.width * scale)),
            max(1, round(image.height * scale)),
        )
        resized = image.resize(resized_size, method)
        transformed = image_module.new("RGBA", (width, height))
        offset = anchored_offset(
            width - resized.width, height - resized.height, anchor
        )
        transformed.alpha_composite(resized, offset)
        return transformed
    scale = max(width / image.width, height / image.height)
    resized_size = (
        max(width, round(image.width * scale)),
        max(height, round(image.height * scale)),
    )
    resized = image.resize(resized_size, method)
    offset = anchored_offset(
        resized.width - width, resized.height - height, anchor
    )
    return resized.crop((offset[0], offset[1], offset[0] + width, offset[1] + height))


def emote_rgb565a8_bytes(image: Any, swap_color_bytes: int) -> bytes:
    pixels = image.tobytes()
    pixel_count = image.width * image.height
    colors = bytearray(pixel_count * 2)
    alpha = bytearray(pixel_count)
    color_offset = 0
    alpha_offset = 0
    for index in range(0, len(pixels), 4):
        red, green, blue, opacity = pixels[index : index + 4]
        word = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3)
        struct.pack_into(">H" if swap_color_bytes else "<H", colors,
                         color_offset, word)
        color_offset += 2
        alpha[alpha_offset] = opacity
        alpha_offset += 1
    header = struct.pack(
        "<IHHHH",
        0x00000A19,
        image.width,
        image.height,
        image.width * 2,
        0,
    )
    return header + bytes(colors) + bytes(alpha)


def resolve_loop(image: Any, frame_count: int, value: str) -> bool:
    if value != "auto":
        return value == "true"
    if frame_count == 1:
        return False
    source_loop = image.info.get("loop")
    if source_loop is None:
        return False
    if source_loop == 0:
        return True
    raise ValueError(
        "finite GIF repeat counts cannot be represented by the HAP manifest; "
        "pass --loop true or --loop false"
    )


def source_duration_ms(frame: Any, image: Any, override: int | None) -> int:
    if override is not None:
        return override
    value = frame.info.get("duration", image.info.get("duration", 0))
    if not isinstance(value, int) or isinstance(value, bool) or value < 0:
        raise ValueError("source frame duration must be a non-negative integer")
    return value


def validate_paths(input_path: Path, output_dir: Path) -> None:
    if (
        not input_path.is_file()
        or input_path.is_symlink()
        or input_path.resolve() == output_dir.resolve()
    ):
        raise ValueError("input must be a regular, non-symlink file")
    if output_dir.exists() and (
        not output_dir.is_dir() or output_dir.is_symlink()
    ):
        raise ValueError("output-dir must be a regular directory")


def convert_image_to_raw_assets(args: argparse.Namespace) -> None:
    try:
        from PIL import Image, ImageOps, ImageSequence
    except ImportError as error:
        raise RuntimeError(
            "image conversion requires Pillow in the selected Python"
        ) from error

    if not args.asset_name or len(args.asset_name) > 95:
        raise ValueError("asset-name must contain 1..95 characters")
    validate_paths(args.input, args.output_dir)
    args.output_dir.mkdir(parents=True, exist_ok=True)

    with Image.open(args.input) as image:
        if image.format not in SUPPORTED_FORMATS:
            raise ValueError(
                f"unsupported input format {image.format!r}; "
                "expected PNG, JPEG, or GIF"
            )
        frame_count = getattr(image, "n_frames", 1)
        loop = resolve_loop(image, frame_count, args.loop)
        frames: list[tuple[str, int, bytes]] = []
        for index, source_frame in enumerate(ImageSequence.Iterator(image)):
            duration_ms = source_duration_ms(
                source_frame, image, args.duration_ms
            )
            is_last = index + 1 == frame_count
            if (loop or not is_last) and duration_ms == 0:
                raise ValueError(
                    "every advancing frame needs a positive duration; "
                    "pass --duration-ms to override missing or zero GIF timing"
                )
            filename = f"frame-{index:04d}.rgb565"
            rendered = render_frame(
                source_frame,
                args.width,
                args.height,
                args.fit,
                args.anchor,
                args.background,
                args.resample,
                Image,
                ImageOps,
            )
            frames.append((filename, duration_ms, rgb565_bytes(rendered)))

    if not frames:
        raise ValueError("input image contains no frames")

    generated_names = {filename for filename, _, _ in frames}
    for path in args.output_dir.iterdir():
        if (
            path.is_file()
            and not path.is_symlink()
            and GENERATED_FRAME_PATTERN.fullmatch(path.name)
            and path.name not in generated_names
        ):
            path.unlink()

    for filename, _, content in frames:
        destination = args.output_dir / filename
        temporary = args.output_dir / f".{filename}.tmp"
        temporary.write_bytes(content)
        temporary.replace(destination)

    manifest = {
        "asset_name": args.asset_name,
        "width": args.width,
        "height": args.height,
        "loop": loop,
        "frames": [
            {"file": filename, "duration_ms": duration_ms}
            for filename, duration_ms, _ in frames
        ],
    }
    write_text_atomic(
        args.output_dir / "manifest.json",
        json.dumps(manifest, indent=2) + "\n",
    )


def convert_image_to_emote_icon(args: argparse.Namespace) -> None:
    try:
        from PIL import Image, ImageOps
    except ImportError as error:
        raise RuntimeError(
            "image conversion requires Pillow in the selected Python"
        ) from error

    if not args.input.is_file() or args.input.is_symlink():
        raise ValueError("input must be a regular, non-symlink file")
    if args.output.exists() and (
        not args.output.is_file() or args.output.is_symlink()
    ):
        raise ValueError("output must be a regular file path")

    with Image.open(args.input) as image:
        if image.format not in SUPPORTED_FORMATS - {"GIF"}:
            raise ValueError(
                f"unsupported input format {image.format!r}; "
                "expected PNG or JPEG"
            )
        rendered = render_rgba_frame(
            image,
            args.width,
            args.height,
            args.fit,
            args.anchor,
            args.resample,
            Image,
            ImageOps,
        )

    args.output.parent.mkdir(parents=True, exist_ok=True)
    temporary = args.output.with_name(f".{args.output.name}.tmp")
    temporary.write_bytes(
        emote_rgb565a8_bytes(rendered, args.swap_color_bytes)
    )
    temporary.replace(args.output)


def patch_emote_eaf_black_palette(path: Path) -> int:
    """Turn an EAF frame's opaque-black palette entries into transparency.

    ESP Emote treats palette entries whose four bytes are all zero as fully
    transparent. The upstream emoji collection uses opaque black palette
    entries (00 00 00 FF) for its matte. This deliberately keys exact black
    only; dark coloured facial details remain intact.
    """
    payload = bytearray(path.read_bytes())
    if len(payload) < 16 or payload[:4] != b"\x89EAF":
        raise ValueError(f"{path} is not an EAF file")
    frame_count = struct.unpack_from("<I", payload, 4)[0]
    asset_length = struct.unpack_from("<I", payload, 12)[0]
    table_end = 16 + frame_count * 8
    if frame_count == 0 or table_end > len(payload):
        raise ValueError(f"{path} has an invalid EAF frame table")
    if asset_length != len(payload) - 16:
        raise ValueError(f"{path} has an invalid EAF asset length")

    patched = 0
    for index in range(frame_count):
        frame_size, frame_offset = struct.unpack_from("<II", payload, 16 + index * 8)
        frame_start = table_end + frame_offset
        frame_end = frame_start + frame_size
        if frame_size < 2 or frame_end > len(payload) or payload[frame_start:frame_start + 2] != b"ZZ":
            raise ValueError(f"{path} frame {index} is outside the EAF payload")
        frame = frame_start + 2
        if payload[frame:frame + 2] != b"_S":
            continue
        if frame + 18 > frame_end:
            raise ValueError(f"{path} frame {index} has an incomplete EAF header")
        bit_depth = payload[frame + 9]
        if bit_depth not in (4, 8):
            continue
        block_count = struct.unpack_from("<H", payload, frame + 14)[0]
        palette_start = frame + 18 + block_count * 4
        palette_end = palette_start + (1 << bit_depth) * 4
        if palette_end > frame_end:
            raise ValueError(f"{path} frame {index} has an invalid EAF palette")
        for color_offset in range(palette_start, palette_end, 4):
            if payload[color_offset:color_offset + 4] == b"\x00\x00\x00\xff":
                payload[color_offset + 3] = 0
                patched += 1

    checksum = sum(payload[16:]) & 0xFFFFFFFF
    struct.pack_into("<I", payload, 8, checksum)
    temporary = path.with_name(f".{path.name}.tmp")
    temporary.write_bytes(payload)
    temporary.replace(path)
    return patched


def key_emote_eaf_directory(args: argparse.Namespace) -> None:
    if not args.directory.is_dir() or args.directory.is_symlink():
        raise ValueError("directory must be a regular, non-symlink directory")
    eaf_paths = sorted(
        path for path in args.directory.glob("*.eaf")
        if path.is_file() and not path.is_symlink()
    )
    if not eaf_paths:
        raise ValueError("directory must contain at least one regular .eaf file")
    patched_entries = sum(patch_emote_eaf_black_palette(path) for path in eaf_paths)
    write_text_atomic(
        args.output_stamp,
        f"eaf_files={len(eaf_paths)}\npatched_palette_entries={patched_entries}\n",
    )


def main() -> None:
    args = parse_args()
    if args.command == "bundle":
        generate_raw_asset_bundle(
            args.input_dir, args.output_c, args.output_h, args.symbol
        )
        return

    if args.command == "emote-icon":
        convert_image_to_emote_icon(args)
        return

    if args.command == "emote-eaf-key":
        key_emote_eaf_directory(args)
        return

    convert_image_to_raw_assets(args)
    if args.command == "convert-and-bundle":
        generate_raw_asset_bundle(
            args.output_dir, args.output_c, args.output_h, args.symbol
        )


if __name__ == "__main__":
    main()
