#!/usr/bin/env python3
"""Render the finite Chinese UI copy as crisp, styled bitmap artwork."""

from __future__ import annotations

import argparse
import json
import pathlib

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

from build_answers import load_answers


SCALE = 4
SCREEN_SIZE = (240, 320)
ANSWER_SIZE = (160, 104)

DEFAULT_SERIF_HEAVY = pathlib.Path(
    "/Users/milekong/Library/Fonts/SourceHanSerifSC-Heavy.otf"
)
DEFAULT_SERIF_SEMIBOLD = pathlib.Path(
    "/Users/milekong/Library/Fonts/SourceHanSerifSC-SemiBold.otf"
)
DEFAULT_SANS = pathlib.Path(
    "/Users/milekong/Library/Fonts/SourceHanSansSC-Medium.otf"
)


def _font(path: pathlib.Path, size: int) -> ImageFont.FreeTypeFont:
    if not path.is_file():
        raise FileNotFoundError(f"required font is missing: {path}")
    return ImageFont.truetype(str(path), size * SCALE)


def _text_mask(
    size: tuple[int, int],
    text: str,
    font: ImageFont.FreeTypeFont,
    center: tuple[float, float],
    spacing: int = 0,
) -> Image.Image:
    mask = Image.new("L", (size[0] * SCALE, size[1] * SCALE), 0)
    draw = ImageDraw.Draw(mask)
    draw.multiline_text(
        (center[0] * SCALE, center[1] * SCALE),
        text,
        font=font,
        fill=255,
        anchor="mm",
        align="center",
        spacing=spacing * SCALE,
    )
    return mask


def _gradient(size: tuple[int, int], top: str, bottom: str) -> Image.Image:
    top_rgb = Image.new("RGB", (1, 1), top).getpixel((0, 0))
    bottom_rgb = Image.new("RGB", (1, 1), bottom).getpixel((0, 0))
    image = Image.new("RGBA", (size[0] * SCALE, size[1] * SCALE))
    draw = ImageDraw.Draw(image)
    for y in range(image.height):
        ratio = y / max(1, image.height - 1)
        rgb = tuple(round(top_rgb[i] * (1 - ratio) + bottom_rgb[i] * ratio) for i in range(3))
        draw.line((0, y, image.width, y), fill=(*rgb, 255))
    return image


def _composite_styled_text(
    canvas: Image.Image,
    text: str,
    font_path: pathlib.Path,
    font_size: int,
    center: tuple[float, float],
    *,
    top: str,
    bottom: str,
    outline: str,
    shadow: str,
    outline_px: int = 1,
    shadow_offset: tuple[int, int] = (1, 2),
    spacing: int = 0,
) -> None:
    native_size = (canvas.width // SCALE, canvas.height // SCALE)
    mask = _text_mask(native_size, text, _font(font_path, font_size), center, spacing)
    radius = outline_px * SCALE * 2 + 1
    outline_mask = mask.filter(ImageFilter.MaxFilter(radius))
    outline_only = ImageChops.subtract(outline_mask, mask)
    shadow_mask = Image.new("L", mask.size, 0)
    shadow_mask.paste(mask, (shadow_offset[0] * SCALE, shadow_offset[1] * SCALE))
    shadow_layer = Image.new("RGBA", canvas.size, shadow)
    canvas.alpha_composite(Image.composite(shadow_layer, Image.new("RGBA", canvas.size), shadow_mask))
    outline_layer = Image.new("RGBA", canvas.size, outline)
    canvas.alpha_composite(Image.composite(outline_layer, Image.new("RGBA", canvas.size), outline_only))
    fill = _gradient(native_size, top, bottom)
    canvas.alpha_composite(Image.composite(fill, Image.new("RGBA", canvas.size), mask))


def _draw_plain(
    canvas: Image.Image,
    text: str,
    font_path: pathlib.Path,
    font_size: int,
    center: tuple[float, float],
    fill: str,
    *,
    stroke_fill: str | None = None,
    stroke_width: int = 0,
) -> None:
    draw = ImageDraw.Draw(canvas)
    draw.text(
        (center[0] * SCALE, center[1] * SCALE),
        text,
        font=_font(font_path, font_size),
        fill=fill,
        anchor="mm",
        stroke_width=stroke_width * SCALE,
        stroke_fill=stroke_fill,
    )


def _pill(canvas: Image.Image, box: tuple[int, int, int, int]) -> None:
    draw = ImageDraw.Draw(canvas)
    scaled = tuple(value * SCALE for value in box)
    draw.rounded_rectangle(
        scaled,
        radius=15 * SCALE,
        fill=(35, 23, 91, 232),
        outline=(255, 216, 126, 235),
        width=1 * SCALE,
    )
    inner = (scaled[0] + 3 * SCALE, scaled[1] + 3 * SCALE,
             scaled[2] - 3 * SCALE, scaled[3] - 3 * SCALE)
    draw.rounded_rectangle(
        inner,
        radius=12 * SCALE,
        outline=(126, 96, 230, 170),
        width=1 * SCALE,
    )


def _new_overlay() -> Image.Image:
    return Image.new("RGBA", (SCREEN_SIZE[0] * SCALE, SCREEN_SIZE[1] * SCALE), (0, 0, 0, 0))


def render_fixed_overlays(
    serif_heavy: pathlib.Path,
    sans: pathlib.Path,
) -> dict[str, Image.Image]:
    overlays: dict[str, Image.Image] = {}

    idle = _new_overlay()
    _draw_plain(idle, "✦  THE BOOK OF ANSWERS  ✦", sans, 9, (120, 42), "#b7baff")
    _composite_styled_text(
        idle, "答案\n之书", serif_heavy, 25, (116, 153),
        top="#fffbdc", bottom="#d49431", outline="#6f3b13", shadow="#160d45cc",
        outline_px=1, shadow_offset=(2, 3), spacing=0,
    )
    _pill(idle, (24, 278, 216, 309))
    _draw_plain(idle, "按住右侧任意按键", sans, 16, (120, 294), "#fff3c7", stroke_fill="#2c174f", stroke_width=1)
    overlays["idle"] = idle

    listening = _new_overlay()
    _draw_plain(listening, "LISTENING", sans, 9, (120, 18), "#abb5ff")
    _composite_styled_text(
        listening, "说出你的问题", serif_heavy, 25, (120, 43),
        top="#fffbdc", bottom="#d89b37", outline="#673719", shadow="#170e49cc",
        outline_px=1, shadow_offset=(1, 2),
    )
    _draw_plain(listening, "正在感应你的声音", sans, 19, (120, 232), "#fff3cf", stroke_fill="#34226c", stroke_width=1)
    _pill(listening, (27, 278, 213, 307))
    _draw_plain(listening, "请继续按住，不要松开", sans, 14, (120, 293), "#e9e2ff")
    overlays["listening"] = listening

    page_turn = _new_overlay()
    _draw_plain(page_turn, "THE ANSWER AWAKENS", sans, 8, (120, 17), "#abb5ff")
    _composite_styled_text(
        page_turn, "答案正在显现", serif_heavy, 25, (120, 43),
        top="#fffbdc", bottom="#d89b37", outline="#673719", shadow="#170e49cc",
        outline_px=1, shadow_offset=(1, 2),
    )
    _draw_plain(page_turn, "命运之书 · 为你翻开", sans, 15, (120, 279), "#e6ddff", stroke_fill="#241758", stroke_width=1)
    overlays["page_turn"] = page_turn

    answer = _new_overlay()
    _draw_plain(answer, "THE ANSWER IS", sans, 9, (120, 78), "#947044")
    _composite_styled_text(
        answer, "答案是", serif_heavy, 20, (120, 101),
        top="#6f4d95", bottom="#38204f", outline="#c5964d", shadow="#ffffff88",
        outline_px=1, shadow_offset=(1, 1),
    )
    _draw_plain(answer, "按住右侧任意按键", sans, 14, (120, 250), "#785d3f")
    overlays["answer"] = answer

    too_short = _new_overlay()
    _composite_styled_text(
        too_short, "再试一次", serif_heavy, 24, (120, 111),
        top="#fffbdc", bottom="#d89b37", outline="#673719", shadow="#170e49cc",
        outline_px=1, shadow_offset=(1, 2),
    )
    _draw_plain(too_short, "你的问题太短了", sans, 20, (120, 174), "#fff1ca", stroke_fill="#2a174f", stroke_width=1)
    _draw_plain(too_short, "请按住重试", sans, 16, (120, 214), "#d9d1ff")
    overlays["too_short"] = too_short

    mic_error = _new_overlay()
    _composite_styled_text(
        mic_error, "暂时无法聆听", serif_heavy, 21, (120, 106),
        top="#fffbdc", bottom="#d89b37", outline="#673719", shadow="#170e49cc",
        outline_px=1, shadow_offset=(1, 2),
    )
    _draw_plain(mic_error, "麦克风没有准备好", sans, 19, (120, 178), "#fff1ca", stroke_fill="#2a174f", stroke_width=1)
    _draw_plain(mic_error, "请重新尝试", sans, 16, (120, 216), "#d9d1ff")
    overlays["mic_error"] = mic_error

    return {
        name: image.resize(SCREEN_SIZE, Image.Resampling.LANCZOS)
        for name, image in overlays.items()
    }


def split_answer(answer: str) -> list[str]:
    if len(answer) <= 6:
        return [answer]
    split = len(answer) // 2
    return [answer[:split], answer[split:]]


def render_answer_image(answer: str, serif_semibold: pathlib.Path) -> Image.Image:
    canvas = Image.new("RGBA", (ANSWER_SIZE[0] * SCALE, ANSWER_SIZE[1] * SCALE), "#fff6da")
    lines = split_answer(answer)
    if len(lines) == 1:
        size = 31 if len(answer) <= 4 else 26
        text = answer
        center_y = 52
        spacing = 0
    else:
        size = 24
        text = "\n".join(lines)
        center_y = 51
        spacing = 4
    _composite_styled_text(
        canvas,
        text,
        serif_semibold,
        size,
        (80, center_y),
        top="#5c3d78",
        bottom="#2e1b45",
        outline="#c99a4a",
        shadow="#ffffffb0",
        outline_px=1,
        shadow_offset=(1, 1),
        spacing=spacing,
    )
    return canvas.convert("RGB").resize(ANSWER_SIZE, Image.Resampling.LANCZOS)


def render_all_text_art(
    answers: list[str],
    serif_heavy: pathlib.Path,
    serif_semibold: pathlib.Path,
    sans: pathlib.Path,
) -> tuple[dict[str, Image.Image], list[Image.Image]]:
    return (
        render_fixed_overlays(serif_heavy, sans),
        [render_answer_image(answer, serif_semibold) for answer in answers],
    )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--answers", type=pathlib.Path, required=True)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--serif-heavy", type=pathlib.Path, default=DEFAULT_SERIF_HEAVY)
    parser.add_argument("--serif-semibold", type=pathlib.Path, default=DEFAULT_SERIF_SEMIBOLD)
    parser.add_argument("--sans", type=pathlib.Path, default=DEFAULT_SANS)
    args = parser.parse_args()
    answer_texts = load_answers(args.answers)
    fixed, answers = render_all_text_art(
        answer_texts, args.serif_heavy, args.serif_semibold, args.sans
    )
    args.output.mkdir(parents=True, exist_ok=True)
    answer_dir = args.output / "answers"
    answer_dir.mkdir(parents=True, exist_ok=True)
    for name, image in fixed.items():
        image.save(args.output / f"{name}.png", optimize=True)
    for index, image in enumerate(answers):
        image.save(answer_dir / f"{index:02d}.png", optimize=True)
    (args.output / "manifest.json").write_text(
        json.dumps(
            {
                "format": 1,
                "answers": answer_texts,
                "generator": "tools/render_text_art.py",
            },
            ensure_ascii=False,
            indent=2,
        ) + "\n",
        encoding="utf-8",
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
