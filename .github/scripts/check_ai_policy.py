#!/usr/bin/env python3
"""AI 方針の参照と、新規コミットで申告されたトレーラーを検査する。"""

from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

# 各プロジェクトでも単独で動くよう、終了値は SPEC 10.3 に合わせる。
CHECK_FAILED, INTERNAL_ERROR = 10, 50
VERSION = "1.1"
COMMON = "https://github.com/kurochan001/kirima-meta/blob/main/"
# 文言の脱落を検出する。実際に何を実行したか、出力の由来は判定しない。
COMMERCIAL_RULES = {
    "": (
        "## Use of commercial simulators and other commercial EDA tools",
        "- Running commercial simulators or other commercial electronic design automation (EDA) tools "
        "for the purpose of development, investigation, comparison, or verification within this project",
        "Do not run or compare these products or ask others to do so.",
        "Do not reverse engineer, decompile, disassemble or inspect their internals.",
        "Do not use their output or diagnostics.",
    ),
    ".ja": (
        "## 商用シミュレータおよびその他の商用EDAツールの取り扱い",
        "- 本プロジェクトの開発・調査・比較・検証を目的として、商用シミュレータやその他の商用EDAツールを実行すること",
        "実行も比較もせず、第三者にも依頼しません。",
        "リバースエンジニアリング、逆コンパイル、逆アセンブル、内部の調査を行いません。",
        "出力や診断を利用しません。",
    ),
}
AI_NAME = re.compile(
    r"(?:claude(?:\s+(?:code|opus|sonnet|haiku))?|codex|openai|chatgpt|gpt|"
    r"(?:github\s+)?copilot|gemini|opencode|antigravity|cursor|aider)"
    r"(?:[\s:-]+(?:[0-9].*|bot|agent|ai|\[bot\]))?",
    re.IGNORECASE,
)
BOT_ADDRESS = re.compile(
    r"(?:noreply@anthropic\.com|codex@openai\.com|(?:\d+\+)?"
    r"(?:copilot|copilot-swe-agent)(?:\[bot\])?@users\.noreply\.github\.com)>",
    re.IGNORECASE,
)
PERSON = {"co-authored-by", "approved-by", "reviewed-by", "signed-off-by"}
SHA = re.compile(r"[0-9a-f]{40}|[0-9a-f]{64}")


def valid_assistance(value: str) -> bool:
    tool, sep, model = value.partition(":")
    # モデル ID はプロバイダー名や量子化の指定などに : を含むことがある。
    return bool(
        sep
        and all(
            any(c.isalnum() for c in part)
            and part == part.strip(" :")
            and part.casefold() != "default"
            and part.isprintable()
            and not re.search(r"[<>]", part)
            for part in (tool, model)
        )
    )


def trailer_problems(trailers: str) -> list[str]:
    """Git が末尾のトレーラーとして認識した行を調べる。本文から利用を推測しない。"""
    problems = []
    seen = set()
    for line in trailers.splitlines():
        key, _, value = line.partition(":")
        value = value.strip()
        if key.lower() == "assisted-by":
            if key != "Assisted-by" or not valid_assistance(value):
                problems.append("Assisted-by: <tool>:<model> の書式を確認してください")
            elif value in seen:
                problems.append("同じ Assisted-by が重複しています")
            seen.add(value)
        elif key.lower() in PERSON:
            name, _, email = value.partition("<")
            if AI_NAME.fullmatch(name.strip()) or BOT_ADDRESS.fullmatch(email):
                problems.append(
                    f"{key} の AI 名義を確認してください。AI の記録には Assisted-by を使います"
                )
    return problems


def commit_problems(root: Path, base: str, head: str) -> list[str]:
    if not SHA.fullmatch(base) or not SHA.fullmatch(head):
        raise ValueError("比較元と対象には完全なコミット SHA が必要です")
    # 新規ブランチでは、導入前の全履歴を再審査しない。
    revisions = ["-1", head] if not base.strip("0") else [f"{base}..{head}"]
    output = subprocess.run(
        [
            "git",
            "log",
            "-z",
            "--format=%H%x00%(trailers:only,unfold)",
            *revisions,
            "--",
        ],
        cwd=root,
        check=True,
        capture_output=True,
        encoding="utf-8",
        errors="replace",
    ).stdout
    fields = output.removesuffix("\0").split("\0") if output else []
    problems = []
    for sha, trailers in zip(fields[::2], fields[1::2], strict=True):
        problems.extend(f"{sha[:12]} {p}" for p in trailer_problems(trailers))
    return problems


def document_problems(root: Path, *, shared: bool) -> list[str]:
    problems = []
    for suffix, version in (("", f"Version {VERSION}"), (".ja", f"第 {VERSION} 版")):
        policy = f"AI_POLICY{suffix}.md"
        peer = "AI_POLICY.md" if suffix else "AI_POLICY.ja.md"
        readme = f"README{suffix}.md"
        required = {
            policy: [f"**{version} ·", f"]({peer})", "Assisted-by:", "Co-Authored-By"]
        }
        if shared:
            required[policy].extend(["Approved-by", "Reviewed-by", "GPL", "LGPL"])
        else:
            required[policy].append(f"]({COMMON}{policy})")
        if not suffix or shared or (root / readme).exists():
            required[readme] = [f"]({policy})"]
        for filename, terms in required.items():
            path = root / filename
            if not path.is_file() or path.is_symlink():
                problems.append(f"{filename} がありません")
                continue
            text = path.read_text(encoding="utf-8")
            problems.extend(
                f"{filename} に {term} がありません"
                for term in terms
                if term not in text
            )
            if filename == policy:
                heading, *clauses = COMMERCIAL_RULES[suffix]
                _, found, rest = text.partition(f"\n{heading}\n")
                if not found:
                    problems.append(f"{policy} に {heading} がありません")
                    continue
                section = rest.partition("\n## ")[0]
                problems.extend(
                    f"{policy} の規定に「{s}」がありません"
                    for s in clauses
                    if s not in section
                )
    agents = root / "AGENTS.md"
    if (
        not agents.is_file()
        or agents.is_symlink()
        or "](AI_POLICY.md)" not in agents.read_text(encoding="utf-8")
    ):
        problems.append("AGENTS.md から AI_POLICY.md を参照してください")
    return problems


def main(args: list[str]) -> int:
    root = Path.cwd()
    shared = args[:1] == ["--shared"]
    if shared:
        args = args[1:]
    if len(args) not in (0, 2):
        print(
            "usage: check_ai_policy.py [--shared] [BASE_SHA HEAD_SHA]", file=sys.stderr
        )
        return INTERNAL_ERROR
    try:
        problems = document_problems(root, shared=shared)
        if args:
            problems += commit_problems(root, args[0], args[1])
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f"検査を完了できませんでした ({type(exc).__name__})", file=sys.stderr)
        return INTERNAL_ERROR
    for problem in problems:
        print(problem, file=sys.stderr)
    return CHECK_FAILED if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
