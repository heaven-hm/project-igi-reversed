"""Viewer verification helpers: the image checks a capture is judged by.

These are plain unit tests (no retail executable, no built viewer) so the
portable CI leg exercises them.  They pin both directions the capture test
relies on: a real frame passes the content checks, an all-black or flat fill
fails them, and a frame that differs from the golden fails the tolerance.
"""
from __future__ import annotations

import struct
from pathlib import Path

import pytest

from tests.viewer_image import (
    Image,
    ImageError,
    crop,
    differing_pixel_fraction,
    image_stats,
    mean_absolute_difference,
    read_image,
    write_png,
)


def _pattern(width: int, height: int) -> Image:
    pixels = bytearray()
    for y in range(height):
        for x in range(width):
            pixels += bytes(((x * 37) % 256, (y * 53) % 256, ((x + y) * 29) % 256))
    return Image(width, height, bytes(pixels))


def _flat(width: int, height: int, colour: tuple[int, int, int]) -> Image:
    return Image(width, height, bytes(colour) * (width * height))


def _write_bmp(path: Path, image: Image, top_down: bool = False, bit_depth: int = 32) -> None:
    source_bytes = bit_depth // 8
    stride = ((image.width * source_bytes + 3) // 4) * 4
    raw = bytearray()
    row_order = range(image.height) if top_down else range(image.height - 1, -1, -1)
    for row in row_order:
        line = bytearray()
        for column in range(image.width):
            red, green, blue = image.pixel(column, row)
            line += bytes((blue, green, red))[:source_bytes] if bit_depth == 24 else bytes((blue, green, red, 255))
        line += b"\x00" * (stride - len(line))
        raw += line
    header = bytearray(54)
    header[0:2] = b"BM"
    struct.pack_into("<I", header, 2, 54 + len(raw))
    struct.pack_into("<I", header, 10, 54)
    struct.pack_into("<I", header, 14, 40)
    struct.pack_into("<i", header, 18, image.width)
    struct.pack_into("<i", header, 22, -image.height if top_down else image.height)
    struct.pack_into("<H", header, 26, 1)
    struct.pack_into("<H", header, 28, bit_depth)
    path.write_bytes(bytes(header) + bytes(raw))


def test_png_round_trip_preserves_pixels(tmp_path: Path) -> None:
    source = _pattern(31, 17)
    path = tmp_path / "pattern.png"
    write_png(source, path)
    decoded = read_image(path)
    assert (decoded.width, decoded.height) == (source.width, source.height)
    assert decoded.pixels == source.pixels


def test_bmp_reader_handles_bottom_up_and_top_down_rows(tmp_path: Path) -> None:
    source = _pattern(7, 5)
    for top_down in (False, True):
        path = tmp_path / f"pattern-{'top' if top_down else 'bottom'}.bmp"
        _write_bmp(path, source, top_down=top_down)
        decoded = read_image(path)
        assert (decoded.width, decoded.height) == (7, 5)
        assert decoded.pixel(0, 0) == source.pixel(0, 0)
        assert decoded.pixel(6, 4) == source.pixel(6, 4)
        assert decoded.pixels == source.pixels


def test_bmp_reader_handles_24_bit_frames(tmp_path: Path) -> None:
    source = _pattern(5, 3)
    path = tmp_path / "pattern-24.bmp"
    _write_bmp(path, source, bit_depth=24)
    assert read_image(path).pixels == source.pixels


def test_read_image_refuses_a_file_that_is_not_an_image(tmp_path: Path) -> None:
    path = tmp_path / "junk.bin"
    path.write_bytes(b"not an image at all")
    with pytest.raises(ImageError):
        read_image(path)


def test_all_black_capture_is_not_treated_as_content() -> None:
    stats = image_stats(_flat(64, 48, (0, 0, 0)))
    assert stats.non_black_fraction == 0.0
    assert stats.distinct_colours == 1
    assert stats.mean_luminance == 0.0


def test_a_flat_fill_has_no_content_beyond_its_single_colour() -> None:
    stats = image_stats(_flat(64, 48, (12, 80, 200)))
    assert stats.non_black_fraction == 1.0
    assert stats.distinct_colours == 1
    assert stats.mean_luminance > 0.0


def test_a_rendered_frame_reports_lit_pixels_and_several_colours() -> None:
    stats = image_stats(_pattern(64, 48))
    assert stats.non_black_fraction > 0.9
    assert stats.distinct_colours > 16
    assert stats.mean_luminance > 8.0


def test_identical_frames_have_zero_difference() -> None:
    frame = _pattern(20, 10)
    assert mean_absolute_difference(frame, frame) == 0.0
    assert differing_pixel_fraction(frame, frame, 24) == 0.0


def test_mean_absolute_difference_measures_the_channel_error() -> None:
    left = _flat(10, 10, (100, 100, 100))
    right = _flat(10, 10, (104, 100, 100))
    assert mean_absolute_difference(left, right) == pytest.approx(4 / 3)


def test_differing_pixel_fraction_counts_pixels_past_the_threshold() -> None:
    left = _flat(10, 10, (100, 100, 100))
    pixels = bytearray(left.pixels)
    for column in range(5):
        base = column * 3
        pixels[base:base + 3] = bytes((200, 200, 200))
    right = Image(10, 10, bytes(pixels))
    assert differing_pixel_fraction(left, right, 24) == pytest.approx(0.05)
    assert differing_pixel_fraction(left, right, 200) == 0.0


def test_comparison_refuses_images_of_different_sizes() -> None:
    with pytest.raises(ImageError):
        mean_absolute_difference(_flat(4, 4, (1, 2, 3)), _flat(5, 4, (1, 2, 3)))


def test_crop_returns_the_requested_region() -> None:
    source = _pattern(16, 12)
    region = crop(source, (4, 2, 10, 6))
    assert (region.width, region.height) == (6, 4)
    for y in range(4):
        for x in range(6):
            assert region.pixel(x, y) == source.pixel(x + 4, y + 2)


def test_crop_clips_to_the_image_bounds() -> None:
    source = _pattern(16, 12)
    region = crop(source, (12, 8, 40, 40))
    assert (region.width, region.height) == (4, 4)
    assert region.pixel(3, 3) == source.pixel(15, 11)
    assert crop(source, (20, 20, 30, 30)).pixels == b""


def test_region_variety_distinguishes_a_blank_corner_from_a_drawn_one() -> None:
    blank = _flat(640, 480, (170, 132, 132))
    drawn = _pattern(640, 480)
    assert image_stats(crop(blank, (500, 320, 640, 480))).distinct_colours == 1
    assert image_stats(crop(drawn, (500, 320, 640, 480))).distinct_colours > 8
