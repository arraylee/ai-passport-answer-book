#!/usr/bin/env python3
"""Validate a UTF-8 answer corpus and generate a flash-resident C table."""

from __future__ import annotations

import argparse
import pathlib

MAX_ANSWER_CODEPOINTS = 36


def load_answers(path: pathlib.Path) -> list[str]:
    try:
        text = path.read_text(encoding="utf-8", errors="strict")
    except UnicodeDecodeError as exc:
        raise ValueError(f"answer corpus must be valid UTF-8: {exc}") from exc
    answers: list[str] = []
    seen: set[str] = set()
    for line_number, raw in enumerate(text.splitlines(), 1):
        answer = raw.strip()
        if not answer:
            raise ValueError(f"blank answer at line {line_number}")
        if any(ord(char) < 32 or ord(char) == 127 for char in answer):
            raise ValueError(f"control character at line {line_number}")
        if len(answer) > MAX_ANSWER_CODEPOINTS:
            raise ValueError(
                f"answer at line {line_number} exceeds {MAX_ANSWER_CODEPOINTS} code points"
            )
        if answer in seen:
            raise ValueError(f"duplicate answer at line {line_number}: {answer}")
        seen.add(answer)
        answers.append(answer)
    if not answers:
        raise ValueError("answer corpus is empty")
    return answers


def c_string(value: str) -> str:
    return value.replace("\\", "\\\\").replace('"', '\\"')


def render_c(answers: list[str]) -> tuple[str, str, str]:
    header = (
        "#pragma once\n\n"
        "#include <stddef.h>\n\n"
        f"#define AB_ANSWER_COUNT {len(answers)}u\n\n"
        "extern const char *const AB_ANSWERS[AB_ANSWER_COUNT];\n"
    )
    rows = "\n".join(f'    "{c_string(answer)}",' for answer in answers)
    source = (
        '#include "answer_book_answers.h"\n\n'
        "const char *const AB_ANSWERS[AB_ANSWER_COUNT] = {\n"
        f"{rows}\n"
        "};\n"
    )
    glyphs = "".join(sorted({char for answer in answers for char in answer}))
    return header, source, glyphs


def write_text(path: pathlib.Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8", newline="\n")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=pathlib.Path, required=True)
    parser.add_argument("--header", type=pathlib.Path, required=True)
    parser.add_argument("--source", type=pathlib.Path, required=True)
    parser.add_argument("--glyphs", type=pathlib.Path, required=True)
    args = parser.parse_args()
    header, source, glyphs = render_c(load_answers(args.input))
    write_text(args.header, header)
    write_text(args.source, source)
    write_text(args.glyphs, glyphs + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

