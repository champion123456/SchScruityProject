"""Check files referenced by GSP scenes and explicitly declared S16 PCM assets."""
import argparse
import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET


def format_error(path, size, s16_pcm=False):
    """检查文件基本格式；图像解码与字体编译仍使用 GSP 工具链。"""
    with path.open("rb") as stream:
        header = stream.read(24)
    suffix = path.suffix.lower()
    if suffix == ".svg":
        try:
            if ET.parse(path).getroot().tag not in ("svg", "{http://www.w3.org/2000/svg}svg"):
                return "SVG 根节点必须是 svg"
        except ET.ParseError as error:
            return f"SVG XML 解析失败：{error}"
    elif suffix == ".png" and not header.startswith(b"\x89PNG\r\n\x1a\n"):
        return "文件头不是 PNG，请使用原始 PNG 文件"
    elif suffix in (".jpg", ".jpeg") and not header.startswith(b"\xff\xd8\xff"):
        return "文件头不是 JPEG，请使用原始 JPEG 文件"
    elif suffix == ".ttf" and header[:4] not in (b"\x00\x01\x00\x00", b"true"):
        return "文件头不是 TrueType 字体，请使用 TTF 文件"
    elif s16_pcm:
        if header[:4] == b"RIFF" and header[8:12] == b"WAVE":
            return "这是带文件头的 WAV；播放器要求无文件头 PCM，不能只修改后缀"
        if header.startswith((b"ID3", b"OggS", b"fLaC")):
            return "检测到压缩音频文件头；播放器要求无文件头 PCM"
        if size % 2:
            return f"S16 PCM 长度必须是 2 字节的整数倍，实际 {size} 字节"
    return None


def scene_references(value):
    """遍历场景中的素材路径，覆盖对象、模板等嵌套配置。"""
    if isinstance(value, dict):
        for key, child in value.items():
            if key in ("font", "image", "morph_to", "font_charset_file") and isinstance(child, str) and child:
                yield child
            else:
                yield from scene_references(child)
    elif isinstance(value, list):
        for child in value:
            yield from scene_references(child)


def check_assets(scenes, pcm_files=()):
    references = {Path(path): "S16 PCM" for path in pcm_files}
    for scene in map(Path, scenes):
        try:
            data = json.loads(scene.read_text(encoding="utf-8-sig"))
        except (OSError, ValueError) as error:
            raise ValueError(f"{scene}: {error}") from error
        for entry in scene_references(data):
            references.setdefault(scene.parent / entry, scene)
    for path, source in references.items():
        try:
            size = path.stat().st_size
            error = format_error(path, size, source == "S16 PCM") if size else "empty file"
        except OSError as exc:
            error = str(exc)
        if error:
            raise ValueError(f"{source}: {path}: {error}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scenes", nargs="*", type=Path)
    parser.add_argument("--s16-pcm", action="append", default=[], type=Path)
    args = parser.parse_args()
    try:
        check_assets(args.scenes, args.s16_pcm)
    except ValueError as error:
        sys.exit(str(error))
