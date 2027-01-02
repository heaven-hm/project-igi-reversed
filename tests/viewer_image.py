"""Pure-stdlib image reading and comparison for the viewer capture verification.

The runtime writes its captured frame as a 32-bit BMP (shim/src/render_gl.c) and
the viewer CLI may write PNG (runtime/src/viewer*.c).  Both formats are decoded
here with `struct` and `zlib` only, because the repository's test dependencies
carry no imaging library and the comparison must run wherever the suite runs.

An `Image` holds `width`, `height` and `pixels`: `width * height * 3` bytes of
row-major RGB.  The metrics name what they measure in 0..255 channel units and
in pixel fractions so a tolerance in a test reads as its own meaning.
"""
from __future__ import annotations

import struct
import zlib
from dataclasses import dataclass
from pathlib import Path


class ImageError(ValueError):
    """A file is not a readable BMP/PNG image, or carries an unsupported layout."""


@dataclass(frozen=True)
class Image:
    width: int
    height: int
    pixels: bytes  # row-major RGB, three bytes per pixel

    def pixel(self, x: int, y: int) -> tuple[int, int, int]:
        offset = (y * self.width + x) * 3
        return self.pixels[offset], self.pixels[offset + 1], self.pixels[offset + 2]

    def mean_luminance(self) -> float:
        total = 0.0
        for offset in range(0, len(self.pixels), 3):
            red, green, blue = self.pixels[offset:offset + 3]
            total += 0.2126 * red + 0.7152 * green + 0.0722 * blue
        return total / (self.width * self.height)


@dataclass(frozen=True)
class ImageStats:
    width: int
    height: int
    mean_luminance: float
    non_black_fraction: float
    distinct_colours: int


def read_image(path: Path | str) -> Image:
    data = Path(path).read_bytes()
    if data[:2] == b"BM":
        return _read_bmp(data)
    if data[:8] == b"\x89PNG\r\n\x1a\n":
        return _read_png(data)
    raise ImageError(f"{path}: neither a BMP nor a PNG image ({len(data)} bytes)")


def crop(image: Image, box: tuple[int, int, int, int]) -> Image:
    """The sub-image `box = (x0, y0, x1, y1)` clipped to the image's bounds."""
    x0, y0, x1, y1 = box
    left, top = max(0, x0), max(0, y0)
    right, bottom = min(image.width, x1), min(image.height, y1)
    if right <= left or bottom <= top:
        return Image(0, 0, b"")
    pixels = bytearray()
    for y in range(top, bottom):
        row_start = (y * image.width + left) * 3
        pixels += image.pixels[row_start:row_start + (right - left) * 3]
    return Image(right - left, bottom - top, bytes(pixels))


def image_stats(image: Image, black_threshold: int = 8) -> ImageStats:
    """How much real content an image carries: luminance, lit pixels, colours."""
    lit_pixels = 0
    colours: set[tuple[int, int, int]] = set()
    for offset in range(0, len(image.pixels), 3):
        red, green, blue = image.pixels[offset:offset + 3]
        if max(red, green, blue) > black_threshold:
            lit_pixels += 1
        if len(colours) < 4096:
            colours.add((red, green, blue))
    area = image.width * image.height
    return ImageStats(
        width=image.width,
        height=image.height,
        mean_luminance=image.mean_luminance() if area else 0.0,
        non_black_fraction=lit_pixels / area if area else 0.0,
        distinct_colours=len(colours),
    )


def mean_absolute_difference(left: Image, right: Image) -> float:
    """Mean per-channel absolute error in 0..255 units, after a size check."""
    _require_same_size(left, right)
    if not left.pixels:
        return 0.0
    total = sum(abs(a - b) for a, b in zip(left.pixels, right.pixels))
    return total / len(left.pixels)


def differing_pixel_fraction(left: Image, right: Image, channel_threshold: int) -> float:
    """Share of pixels whose any channel differs by more than `channel_threshold`."""
    _require_same_size(left, right)
    if left.width == 0 or left.height == 0:
        return 0.0
    differing = 0
    for offset in range(0, len(left.pixels), 3):
        if (
            abs(left.pixels[offset] - right.pixels[offset]) > channel_threshold
            or abs(left.pixels[offset + 1] - right.pixels[offset + 1]) > channel_threshold
            or abs(left.pixels[offset + 2] - right.pixels[offset + 2]) > channel_threshold
        ):
            differing += 1
    return differing / (left.width * left.height)


def write_png(image: Image, path: Path | str) -> None:
    """Write an 8-bit RGB PNG (filter 0 scanlines); used to commit golden frames."""
    def chunk(kind: bytes, payload: bytes) -> bytes:
        body = kind + payload
        return struct.pack(">I", len(payload)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    scanlines = bytearray()
    stride = image.width * 3
    for row in range(image.height):
        scanlines.append(0)
        start = row * stride
        scanlines += image.pixels[start:start + stride]
    header = struct.pack(">IIBBBBB", image.width, image.height, 8, 2, 0, 0, 0)
    payload = (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", header)
        + chunk(b"IDAT", zlib.compress(bytes(scanlines), 9))
        + chunk(b"IEND", b"")
    )
    Path(path).write_bytes(payload)


def _require_same_size(left: Image, right: Image) -> None:
    if (left.width, left.height) != (right.width, right.height):
        raise ImageError(
            f"image sizes differ: {left.width}x{left.height} vs {right.width}x{right.height}"
        )


def _read_bmp(data: bytes) -> Image:
    if len(data) < 54:
        raise ImageError(f"BMP truncated: {len(data)} bytes")
    pixel_offset = struct.unpack_from("<I", data, 10)[0]
    header_size = struct.unpack_from("<I", data, 14)[0]
    width = struct.unpack_from("<i", data, 18)[0]
    raw_height = struct.unpack_from("<i", data, 22)[0]
    bit_depth = struct.unpack_from("<H", data, 28)[0]
    compression = struct.unpack_from("<I", data, 30)[0]
    if header_size < 40 or compression != 0:
        raise ImageError(f"unsupported BMP header: size={header_size} compression={compression}")
    if bit_depth not in (24, 32):
        raise ImageError(f"unsupported BMP bit depth: {bit_depth}")
    if width <= 0 or raw_height == 0:
        raise ImageError(f"invalid BMP dimensions: {width}x{raw_height}")
    top_down = raw_height < 0
    height = abs(raw_height)
    source_bytes = bit_depth // 8
    stride = ((width * source_bytes + 3) // 4) * 4
    required = pixel_offset + stride * height
    if len(data) < required:
        raise ImageError(f"BMP pixel data truncated: {len(data)} < {required} bytes")
    pixels = bytearray(width * height * 3)
    for row in range(height):
        source_row = row if top_down else height - 1 - row
        start = pixel_offset + source_row * stride
        destination = row * width * 3
        for column in range(width):
            blue = data[start + column * source_bytes]
            green = data[start + column * source_bytes + 1]
            red = data[start + column * source_bytes + 2]
            pixels[destination + column * 3] = red
            pixels[destination + column * 3 + 1] = green
            pixels[destination + column * 3 + 2] = blue
    return Image(width, height, bytes(pixels))


def _read_png(data: bytes) -> Image:
    offset = 8
    width = height = bit_depth = colour_type = interlace = None
    compressed = bytearray()
    while offset + 8 <= len(data):
        length = struct.unpack_from(">I", data, offset)[0]
        kind = data[offset + 4:offset + 8]
        payload = data[offset + 8:offset + 8 + length]
        if len(payload) != length:
            raise ImageError("PNG chunk truncated")
        offset += 12 + length
        if kind == b"IHDR":
            width, height, bit_depth, colour_type, _compression, _filter, interlace = struct.unpack(
                ">IIBBBBB", payload
            )
        elif kind == b"IDAT":
            compressed += payload
        elif kind == b"IEND":
            break
    if width is None or height is None:
        raise ImageError("PNG has no IHDR chunk")
    if bit_depth != 8 or colour_type not in (2, 6) or interlace != 0:
        raise ImageError(
            f"unsupported PNG layout: bit_depth={bit_depth} colour_type={colour_type} interlace={interlace}"
        )
    channels = 3 if colour_type == 2 else 4
    stride = width * channels
    try:
        raw = zlib.decompress(bytes(compressed))
    except zlib.error as exc:
        raise ImageError(f"PNG data stream does not decompress: {exc}") from exc
    if len(raw) < (stride + 1) * height:
        raise ImageError(f"PNG scanlines truncated: {len(raw)} bytes")
    previous = bytearray(stride)
    pixels = bytearray(width * height * 3)
    source = 0
    for row in range(height):
        filter_type = raw[source]
        source += 1
        current = bytearray(raw[source:source + stride])
        source += stride
        _unfilter_scanline(filter_type, current, previous, channels)
        destination = row * width * 3
        for column in range(width):
            base = column * channels
            pixels[destination + column * 3] = current[base]
            pixels[destination + column * 3 + 1] = current[base + 1]
            pixels[destination + column * 3 + 2] = current[base + 2]
        previous = current
    return Image(width, height, bytes(pixels))


def _unfilter_scanline(filter_type: int, current: bytearray, previous: bytearray, channels: int) -> None:
    if filter_type == 0:
        return
    if filter_type == 1:
        for index in range(channels, len(current)):
            current[index] = (current[index] + current[index - channels]) & 0xFF
        return
    if filter_type == 2:
        for index in range(len(current)):
            current[index] = (current[index] + previous[index]) & 0xFF
        return
    if filter_type == 3:
        for index in range(len(current)):
            left = current[index - channels] if index >= channels else 0
            current[index] = (current[index] + ((left + previous[index]) >> 1)) & 0xFF
        return
    if filter_type == 4:
        for index in range(len(current)):
            left = current[index - channels] if index >= channels else 0
            upper_left = previous[index - channels] if index >= channels else 0
            current[index] = (current[index] + _paeth(left, previous[index], upper_left)) & 0xFF
        return
    raise ImageError(f"unknown PNG scanline filter {filter_type}")


def _paeth(left: int, upper: int, upper_left: int) -> int:
    estimate = left + upper - upper_left
    distance_left = abs(estimate - left)
    distance_upper = abs(estimate - upper)
    distance_upper_left = abs(estimate - upper_left)
    if distance_left <= distance_upper and distance_left <= distance_upper_left:
        return left
    if distance_upper <= distance_upper_left:
        return upper
    return upper_left
