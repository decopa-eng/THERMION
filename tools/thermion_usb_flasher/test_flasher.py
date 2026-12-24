from pathlib import Path
import pytest
from thermion_flasher import parse_address, validate_images

@pytest.mark.parametrize(("value", "expected"), [
    ("0x0", 0), ("0x8000", 0x8000), ("0x10000", 0x10000),
    ("32768", 32768), ("0X10_000", 0x10000),
])
def test_parse_address_valid(value, expected):
    assert parse_address(value) == expected

@pytest.mark.parametrize("value", ["", "-1", "0x1000000", "0x1001", "not-hex"])
def test_parse_address_invalid(value):
    with pytest.raises(ValueError):
        parse_address(value)

def test_validate_images_and_sort(tmp_path: Path):
    a, b = tmp_path / "app.bin", tmp_path / "boot.bin"
    a.write_bytes(b"A" * 512)
    b.write_bytes(b"B" * 1024)
    images = validate_images([("0x10000", str(a)), ("0x0", str(b))])
    assert [item.address for item in images] == [0, 0x10000]

def test_reject_overlapping_flash_sectors(tmp_path: Path):
    a, b = tmp_path / "one.bin", tmp_path / "two.bin"
    a.write_bytes(b"A" * 0x1001)
    b.write_bytes(b"B" * 0x1000)
    with pytest.raises(ValueError, match="overlap"):
        validate_images([("0x0", str(a)), ("0x1000", str(b))])

def test_reject_empty_and_non_bin(tmp_path: Path):
    empty, txt = tmp_path / "empty.bin", tmp_path / "image.txt"
    empty.write_bytes(b"")
    txt.write_text("not a firmware image")
    with pytest.raises(ValueError):
        validate_images([("0x0", str(empty))])
    with pytest.raises(ValueError):
        validate_images([("0x0", str(txt))])


def test_validate_images_rejects_missing_flash_offset(tmp_path: Path):
    image = tmp_path / "app.bin"
    image.write_bytes(b"APP")
    with pytest.raises(ValueError, match="address"):
        validate_images([("", str(image))])

def test_validate_images_rejects_missing_address_even_with_other_valid_image(tmp_path: Path):
    valid = tmp_path / "valid.bin"
    missing = tmp_path / "missing.bin"
    valid.write_bytes(b"A" * 512)
    missing.write_bytes(b"B" * 512)
    with pytest.raises(ValueError, match="address"):
        validate_images([("0x10000", str(valid)), ("", str(missing))])
