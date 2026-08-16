#!/usr/bin/env python3
"""Generate deterministic, flash-resident fantasy backgrounds for 240x320 LVGL."""

from __future__ import annotations

import argparse
import json
import math
import pathlib
import random

from PIL import Image, ImageDraw, ImageFilter

from build_answers import load_answers

STATE_NAMES = ("idle", "listening", "page_turn", "answer", "too_short", "mic_error")
TEXT_ART_DIR = pathlib.Path(__file__).resolve().parents[1] / "assets/source/text_art"


def color(value: str) -> tuple[int, int, int]:
    value = value.lstrip("#")
    return tuple(int(value[index : index + 2], 16) for index in (0, 2, 4))


def load_style(path: pathlib.Path) -> dict:
    style = json.loads(path.read_text(encoding="utf-8"))
    if style.get("width") != 240 or style.get("height") != 320:
        raise ValueError("visual assets must be exactly 240x320")
    return style


def base_image(style: dict, accent: tuple[int, int, int] | None = None) -> Image.Image:
    width, height = style["width"], style["height"]
    palette = style["palette"]
    top = color(palette["indigo"])
    bottom = color(palette["night"])
    image = Image.new("RGB", (width, height))
    draw = ImageDraw.Draw(image)
    for y in range(height):
        ratio = y / (height - 1)
        rgb = tuple(round(top[i] * (1 - ratio) + bottom[i] * ratio) for i in range(3))
        draw.line((0, y, width, y), fill=rgb)
    glow = Image.new("RGBA", image.size, (0, 0, 0, 0))
    glow_draw = ImageDraw.Draw(glow)
    glow_color = accent or color(palette["violet"])
    for radius in range(130, 20, -12):
        alpha = max(2, 25 - radius // 7)
        glow_draw.ellipse(
            (120 - radius, 155 - radius, 120 + radius, 155 + radius),
            fill=(*glow_color, alpha),
        )
    image = Image.alpha_composite(image.convert("RGBA"), glow).convert("RGB")
    return image


def add_stars(image: Image.Image, seed: int, count: int = 42) -> None:
    rng = random.Random(seed)
    draw = ImageDraw.Draw(image)
    for _ in range(count):
        x, y = rng.randrange(9, 231), rng.randrange(12, 307)
        radius = 1 if rng.random() < 0.82 else 2
        tone = rng.choice(((255, 248, 190), (174, 184, 255), (255, 255, 255)))
        draw.ellipse((x - radius, y - radius, x + radius, y + radius), fill=tone)
        if radius == 2:
            draw.line((x - 6, y, x + 6, y), fill=tone, width=1)
            draw.line((x, y - 6, x, y + 6), fill=tone, width=1)


def add_rays(image: Image.Image, center: tuple[int, int], seed: int) -> None:
    rng = random.Random(seed)
    overlay = Image.new("RGBA", image.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    cx, cy = center
    for angle in range(0, 360, 12):
        length = rng.randrange(125, 210)
        radians = math.radians(angle + rng.randrange(-3, 4))
        end = (cx + math.cos(radians) * length, cy + math.sin(radians) * length)
        draw.line((cx, cy, *end), fill=(137, 115, 255, rng.randrange(18, 54)), width=1)
    image.paste(Image.alpha_composite(image.convert("RGBA"), overlay).convert("RGB"))


def add_orbits(image: Image.Image, center_y: int = 204) -> None:
    overlay = Image.new("RGBA", image.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    for inset, alpha, width in ((2, 175, 3), (16, 110, 2), (31, 72, 1)):
        draw.ellipse(
            (inset, center_y - 34 + inset // 3, 240 - inset, center_y + 34 - inset // 3),
            outline=(120, 146, 255, alpha),
            width=width,
        )
    blurred = overlay.filter(ImageFilter.GaussianBlur(4))
    image.paste(Image.alpha_composite(image.convert("RGBA"), blurred).convert("RGB"))
    image.paste(Image.alpha_composite(image.convert("RGBA"), overlay).convert("RGB"))


def draw_tarot_cards(image: Image.Image) -> None:
    overlay = Image.new("RGBA", image.size, (0, 0, 0, 0))
    for box, angle in (((5, 112, 49, 178), -14), ((191, 120, 235, 186), 14),
                       ((8, 219, 49, 281), 10), ((191, 221, 232, 283), -11)):
        x1, y1, x2, y2 = box
        card = Image.new("RGBA", (x2 - x1, y2 - y1), (248, 241, 218, 255))
        draw = ImageDraw.Draw(card)
        draw.rectangle((2, 2, card.width - 3, card.height - 3), outline=(201, 162, 85, 255), width=1)
        draw.polygon(
            ((card.width // 2, 8), (card.width // 2 + 4, 14),
             (card.width // 2, 20), (card.width // 2 - 4, 14)),
            outline=(126, 90, 172, 255),
        )
        rotated = card.rotate(angle, resample=Image.Resampling.BICUBIC, expand=True)
        overlay.alpha_composite(rotated, (x1 - (rotated.width - card.width) // 2,
                                          y1 - (rotated.height - card.height) // 2))
    image.paste(Image.alpha_composite(image.convert("RGBA"), overlay).convert("RGB"))


def draw_closed_book(image: Image.Image) -> None:
    glow = Image.new("RGBA", image.size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.rounded_rectangle((56, 77, 185, 247), radius=12, fill=(106, 83, 255, 100))
    glow = glow.filter(ImageFilter.GaussianBlur(14))
    image.paste(Image.alpha_composite(image.convert("RGBA"), glow).convert("RGB"))
    draw = ImageDraw.Draw(image)
    draw.polygon(((68, 87), (173, 80), (183, 232), (73, 244)), fill=(255, 238, 183))
    draw.rounded_rectangle((57, 77, 173, 232), radius=7, fill=(10, 17, 69), outline=(249, 200, 97), width=3)
    draw.rounded_rectangle((66, 87, 164, 221), radius=3, outline=(181, 132, 53), width=2)
    draw.polygon(((115, 108), (122, 121), (115, 134), (108, 121)), fill=(255, 226, 137))
    draw.line((84, 153, 146, 153), fill=(222, 175, 87), width=2)
    draw.line((92, 164, 139, 164), fill=(222, 175, 87), width=1)
    draw.rounded_rectangle((157, 150, 187, 184), radius=7, fill=(147, 85, 25), outline=(255, 216, 126), width=2)
    draw.ellipse((166, 159, 178, 171), fill=(255, 225, 127), outline=(93, 48, 17))


def draw_magic_microphone(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    for radius, tone, width in ((72, (130, 116, 255), 1), (57, (245, 201, 104), 2), (45, (112, 83, 231), 3)):
        draw.ellipse((120 - radius, 151 - radius, 120 + radius, 151 + radius), outline=tone, width=width)
    for angle in range(0, 360, 45):
        rad = math.radians(angle)
        x, y = 120 + int(math.cos(rad) * 72), 151 + int(math.sin(rad) * 72)
        draw.polygon(((x, y - 4), (x + 4, y), (x, y + 4), (x - 4, y)), fill=(255, 227, 151))
    draw.rounded_rectangle((106, 112, 134, 162), radius=14, fill=(53, 35, 131), outline=(255, 232, 167), width=3)
    draw.arc((94, 129, 146, 183), 0, 180, fill=(255, 232, 167), width=3)
    draw.line((120, 181, 120, 197), fill=(255, 232, 167), width=3)
    draw.line((108, 198, 132, 198), fill=(255, 232, 167), width=3)


def draw_open_book(image: Image.Image) -> None:
    glow = Image.new("RGBA", image.size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((22, 75, 218, 250), fill=(124, 99, 255, 120))
    glow = glow.filter(ImageFilter.GaussianBlur(18))
    image.paste(Image.alpha_composite(image.convert("RGBA"), glow).convert("RGB"))
    draw = ImageDraw.Draw(image)
    draw.polygon(((18, 112), (115, 101), (118, 224), (27, 207)), fill=(255, 244, 211), outline=(245, 197, 99))
    draw.polygon(((122, 101), (222, 112), (211, 207), (121, 224)), fill=(255, 249, 225), outline=(245, 197, 99))
    draw.line((119, 104, 120, 223), fill=(154, 105, 47), width=3)
    for y in (134, 151, 168, 185):
        draw.line((40, y, 99, y - 5), fill=(186, 155, 102), width=1)
        draw.line((142, y - 5, 200, y), fill=(186, 155, 102), width=1)
    draw.polygon(((120, 54), (126, 101), (120, 223), (114, 101)), fill=(255, 246, 190))


def draw_answer_card(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((28, 49, 212, 281), radius=9, fill=(75, 51, 128), outline=(255, 228, 151), width=4)
    draw.rounded_rectangle((34, 55, 206, 275), radius=6, fill=(255, 246, 218), outline=(160, 113, 50), width=2)
    draw.rectangle((43, 64, 197, 266), outline=(191, 146, 70), width=1)
    for x, y in ((50, 71), (190, 71), (50, 259), (190, 259)):
        draw.polygon(((x, y - 7), (x + 7, y), (x, y + 7), (x - 7, y)), outline=(151, 100, 40))
    draw.polygon(((120, 83), (130, 96), (120, 109), (110, 96)), fill=(103, 75, 205), outline=(192, 142, 48))
    draw.line((70, 190, 170, 190), fill=(182, 140, 73), width=1)


def draw_error_panel(image: Image.Image, microphone: bool) -> None:
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((30, 79, 210, 244), radius=15, fill=(25, 19, 67), outline=(242, 193, 99), width=2)
    draw.rounded_rectangle((39, 88, 201, 235), radius=11, outline=(116, 91, 205), width=1)
    if microphone:
        draw.rounded_rectangle((108, 109, 132, 151), radius=12, outline=(255, 219, 139), width=3)
        draw.arc((96, 126, 144, 176), 0, 180, fill=(255, 219, 139), width=3)
        draw.line((91, 107, 149, 174), fill=(209, 75, 120), width=4)
    else:
        draw.arc((89, 106, 151, 168), 200, 520, fill=(255, 219, 139), width=4)
        draw.polygon(((139, 110), (157, 112), (145, 126)), fill=(255, 219, 139))


def render_all(style: dict) -> dict[str, Image.Image]:
    seed = int(style["seed"])
    images: dict[str, Image.Image] = {}

    idle = base_image(style)
    add_rays(idle, (120, 170), seed)
    add_stars(idle, seed + 1)
    add_orbits(idle)
    draw_tarot_cards(idle)
    draw_closed_book(idle)
    images["idle"] = idle

    listening = base_image(style, color(style["palette"]["blue"]))
    add_rays(listening, (120, 151), seed + 2)
    add_stars(listening, seed + 3, 34)
    draw_magic_microphone(listening)
    images["listening"] = listening

    page_turn = base_image(style)
    add_rays(page_turn, (120, 155), seed + 4)
    add_stars(page_turn, seed + 5, 48)
    add_orbits(page_turn, 191)
    draw_open_book(page_turn)
    images["page_turn"] = page_turn

    answer = base_image(style, color(style["palette"]["violet"]))
    add_rays(answer, (120, 160), seed + 6)
    add_stars(answer, seed + 7, 40)
    draw_answer_card(answer)
    images["answer"] = answer

    too_short = base_image(style, color(style["palette"]["error"]))
    add_stars(too_short, seed + 8, 24)
    draw_error_panel(too_short, False)
    images["too_short"] = too_short

    mic_error = base_image(style, color(style["palette"]["error"]))
    add_stars(mic_error, seed + 9, 24)
    draw_error_panel(mic_error, True)
    images["mic_error"] = mic_error
    for name, image in tuple(images.items()):
        overlay_path = TEXT_ART_DIR / f"{name}.png"
        if not overlay_path.is_file():
            raise FileNotFoundError(f"missing fixed text artwork: {overlay_path}")
        with Image.open(overlay_path) as overlay:
            if overlay.mode != "RGBA" or overlay.size != image.size:
                raise ValueError(f"invalid fixed text artwork: {overlay_path}")
            images[name] = Image.alpha_composite(
                image.convert("RGBA"), overlay
            ).convert("RGB")
    return images


def to_rgb565(image: Image.Image) -> bytes:
    output = bytearray()
    pixels = image.convert("RGB").tobytes()
    for index in range(0, len(pixels), 3):
        red, green, blue = pixels[index : index + 3]
        value = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3)
        output.extend((value & 0xFF, value >> 8))
    return bytes(output)


def to_i4(image: Image.Image) -> bytes:
    """Encode an even-width RGB image as an LVGL-native I4 palette image."""
    if image.width <= 0 or image.height <= 0 or image.width % 2:
        raise ValueError("I4 image dimensions must be positive and width must be even")
    quantized = image.convert("RGB").quantize(
        colors=16,
        method=Image.Quantize.MAXCOVERAGE,
        dither=Image.Dither.NONE,
    )
    palette_values = quantized.getpalette()[: 16 * 3]
    palette = bytearray()
    for index in range(16):
        offset = index * 3
        red, green, blue = palette_values[offset : offset + 3]
        palette.extend((blue, green, red, 0xFF))
    indices = quantized.tobytes()
    packed = bytearray()
    for index in range(0, len(indices), 2):
        packed.append((indices[index] << 4) | indices[index + 1])
    return bytes(palette + packed)


def load_answer_art(path: pathlib.Path, answers: list[str]) -> list[Image.Image]:
    manifest_path = path.parent / "manifest.json"
    if not manifest_path.is_file():
        raise FileNotFoundError(f"missing text artwork manifest: {manifest_path}")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if manifest.get("answers") != answers:
        raise ValueError("answer text artwork does not match the answer corpus")
    images: list[Image.Image] = []
    for index in range(len(answers)):
        source = path / f"{index:02d}.png"
        if not source.is_file():
            raise FileNotFoundError(f"missing answer text artwork: {source}")
        with Image.open(source) as image:
            if image.mode != "RGB" or image.size != (160, 104):
                raise ValueError(f"invalid answer text artwork: {source}")
            images.append(image.copy())
    extras = sorted(path.glob("*.png"))[len(answers):]
    if extras:
        raise ValueError(f"unexpected answer text artwork: {extras[0]}")
    return images


def render_c(
    images: dict[str, Image.Image],
    answer_images: list[Image.Image],
) -> tuple[str, str]:
    header_rows = ["#pragma once", "", '#include "lvgl.h"', ""]
    source_rows = ['#include "answer_book/ui_assets.h"', ""]
    for name in STATE_NAMES:
        symbol = f"ab_asset_{name}"
        data = to_rgb565(images[name])
        header_rows.append(f"extern const lv_image_dsc_t {symbol};")
        values = ",".join(f"0x{byte:02x}" for byte in data)
        source_rows.extend((
            f"static const uint8_t {symbol}_data[] __attribute__((aligned(4))) = {{{values}}};",
            f"const lv_image_dsc_t {symbol} = {{",
            "    .header.magic = LV_IMAGE_HEADER_MAGIC,",
            "    .header.cf = LV_COLOR_FORMAT_RGB565,",
            "    .header.w = 240,",
            "    .header.h = 320,",
            "    .header.stride = 480,",
            f"    .data_size = sizeof({symbol}_data),",
            f"    .data = {symbol}_data,",
            "};",
            "",
        ))
    header_rows.extend((
        "",
        f"#define AB_ANSWER_IMAGE_COUNT {len(answer_images)}u",
        "extern const lv_image_dsc_t *const ab_answer_images[AB_ANSWER_IMAGE_COUNT];",
    ))
    answer_symbols: list[str] = []
    for index, image in enumerate(answer_images):
        symbol = f"ab_answer_image_{index:02d}"
        answer_symbols.append(symbol)
        data = to_i4(image)
        values = ",".join(f"0x{byte:02x}" for byte in data)
        source_rows.extend((
            f"static const uint8_t {symbol}_data[] __attribute__((aligned(4))) = {{{values}}};",
            f"const lv_image_dsc_t {symbol} = {{",
            "    .header.magic = LV_IMAGE_HEADER_MAGIC,",
            "    .header.cf = LV_COLOR_FORMAT_I4,",
            f"    .header.w = {image.width},",
            f"    .header.h = {image.height},",
            f"    .header.stride = {image.width // 2},",
            f"    .data_size = sizeof({symbol}_data),",
            f"    .data = {symbol}_data,",
            "};",
            "",
        ))
    rows = ",\n".join(f"    &{symbol}" for symbol in answer_symbols)
    source_rows.extend((
        "const lv_image_dsc_t *const ab_answer_images[AB_ANSWER_IMAGE_COUNT] = {",
        rows,
        "};",
        "",
    ))
    return "\n".join(header_rows) + "\n", "\n".join(source_rows)


def write_contact_sheet(
    images: dict[str, Image.Image],
    path: pathlib.Path,
    answer_images: list[Image.Image] | None = None,
) -> None:
    sheet = Image.new("RGB", (240 * 3, 320 * 2), (5, 5, 18))
    for index, name in enumerate(STATE_NAMES):
        image = images[name].copy()
        if name == "answer" and answer_images:
            image.paste(answer_images[0], (40, 116))
        sheet.paste(image, ((index % 3) * 240, (index // 3) * 320))
    path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(path)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--style", type=pathlib.Path, required=True)
    parser.add_argument("--preview", type=pathlib.Path, required=True)
    parser.add_argument("--c-out", type=pathlib.Path, required=True)
    parser.add_argument(
        "--answers",
        type=pathlib.Path,
        default=pathlib.Path(__file__).resolve().parents[1] / "assets/source/answers.txt",
    )
    args = parser.parse_args()
    images = render_all(load_style(args.style))
    answers = load_answers(args.answers)
    answer_images = load_answer_art(TEXT_ART_DIR / "answers", answers)
    header, source = render_c(images, answer_images)
    args.c_out.mkdir(parents=True, exist_ok=True)
    (args.c_out / "answer_book").mkdir(parents=True, exist_ok=True)
    (args.c_out / "answer_book/ui_assets.h").write_text(header, encoding="utf-8")
    (args.c_out / "ui_assets.c").write_text(source, encoding="utf-8")
    write_contact_sheet(images, args.preview, answer_images)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
