#!/usr/bin/env python3
"""Validate the built Ardia Companion observe/apply tool contract.

Runs against a rebuilt binary (`<binary> --tools`) or a captured JSON file:

    python3 tool_contract_check.py
    python3 tool_contract_check.py ./ardia-companion-bin
    python3 tool_contract_check.py --tools-json /tmp/ardia-tools.json

This script never talks to Ardia and never runs a browser action.
"""

from __future__ import annotations

import argparse
import itertools
import json
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

PAGE_MODES = {"off", "summary", "blocks", "media"}

REQUIRED_OPS: dict[str, list[str]] = {
    "tab": [
        "open",
        "activate",
        "close",
        "pin",
        "unpin",
        "mute",
        "unmute",
        "sleep",
        "wake",
        "move",
        "rename",
        "icon",
        "navigate",
        "reload",
    ],
    "group": ["create", "update", "move", "pin", "unpin", "ungroup", "close", "delete"],
    "window": ["create", "close", "focus", "merge", "switch_profile", "set_layout"],
    "split": [
        "create",
        "separate",
        "remove_tab",
        "resize",
        "flip",
        "set_orientation",
    ],
    "bookmark": ["folder.create", "add", "move", "update", "remove"],
    "page": ["click", "fill", "press", "navigate", "wait", "observe", "highlight", "reveal"],
    "media": ["play", "pause", "seek"],
}

EXTRA_ALIASES: dict[str, set[str]] = {
    "window.switch_profile": {
        "window.switch.profile",
        "window.switchprofile",
        "window.profile.switch",
        "window.switchprofile",
        "window.profile",
    },
    "window.set_layout": {
        "window.set.layout",
        "window.setlayout",
        "window.layout.set",
        "window.layout",
    },
    "split.remove_tab": {
        "split.remove.tab",
        "split.removetab",
        "split.tab.remove",
    },
    "split.set_orientation": {
        "split.set.orientation",
        "split.setorientation",
        "split.orientation.set",
        "split.orientation",
    },
    "bookmark.folder.create": {
        "bookmark.folder.create",
        "bookmark.foldercreate",
        "bookmark.create.folder",
        "bookmark.add.folder",
        "bookmark.addfolder",
        "bookmark.folder.add",
        "bookmark.folderadd",
        "bookmark.folder",
    },
}

FAMILY_PLURALS = {
    "tab": "tabs",
    "group": "groups",
    "window": "windows",
    "split": "splits",
    "bookmark": "bookmarks",
    "page": "pages",
    "media": "media",
}

PLAN_KEYS = ("ops", "operations", "plan", "actions")
OP_FIELD_KEYS = ("op", "operation", "action", "type")


def normalize_token(value: str) -> str:
    """Normalize an operation name to lowercase dotted form."""
    text = re.sub(r"([a-z0-9])([A-Z])", r"\1.\2", value.strip())
    text = re.sub(r"[^A-Za-z0-9]+", ".", text).strip(".").lower()
    return re.sub(r"\.+", ".", text)


def canonical_op(family: str, action: str) -> str:
    return f"{family}.{action}"


def all_required_ops() -> list[str]:
    return [
        canonical_op(family, action)
        for family, actions in REQUIRED_OPS.items()
        for action in actions
    ]


def op_aliases(op: str) -> set[str]:
    """Return accepted spelling variants for a canonical operation name."""
    family, action = op.split(".", 1)
    families = {family, FAMILY_PLURALS.get(family, family + "s")}
    action_parts = [part for part in re.split(r"[._]+", action) if part]

    variants: set[str] = set()
    if len(action_parts) <= 2:
        orders = list(itertools.permutations(action_parts))
    else:
        orders = [tuple(action_parts)]
        orders.append(tuple(reversed(action_parts)))
    for order in orders:
        dotted = ".".join(order)
        compact = "".join(order)
        for suffix in {dotted, compact}:
            for fam in families:
                variants.add(f"{fam}.{suffix}")
                variants.add(f"{suffix}.{fam}")
    variants.update(EXTRA_ALIASES.get(op, set()))
    return variants


def walk_schema(node: Any, path: str = "$"):
    """Yield (path, node) pairs for every dict/list node in a schema."""
    if isinstance(node, dict):
        yield path, node
        for key, value in node.items():
            yield from walk_schema(value, f"{path}.{key}")
    elif isinstance(node, list):
        for index, value in enumerate(node):
            yield from walk_schema(value, f"{path}[{index}]")


def scalar_values(node: Any) -> list[tuple[str, Any]]:
    values: list[tuple[str, Any]] = []
    if isinstance(node, dict):
        for key, value in node.items():
            if key in ("enum", "const", "default") and isinstance(value, str):
                values.append((key, value))
            elif key == "enum" and isinstance(value, list):
                for item in value:
                    if isinstance(item, str):
                        values.append(("enum", item))
            if key in ("description", "title"):
                if isinstance(value, str):
                    values.append((key, value))
            values.extend(scalar_values(value))
    elif isinstance(node, list):
        for value in node:
            values.extend(scalar_values(value))
    return values


def collect_apply_op_literals(apply_schema: dict[str, Any]) -> tuple[set[str], list[str]]:
    """Collect declared operation names and description text from apply schema."""
    actual: set[str] = set()
    prose: list[str] = []
    op_pattern = re.compile(
        r"\b((?:tabs?|groups?|windows?|splits?|bookmarks?|pages?|media)"
        r"[._\-\s]+[a-z][a-z0-9_.\-\s]*)\b",
        re.IGNORECASE,
    )

    for path, node in walk_schema(apply_schema):
        if not isinstance(node, dict):
            continue
        for enum_key in ("enum", "const"):
            value = node.get(enum_key)
            if isinstance(value, str):
                actual.add(normalize_token(value))
            elif isinstance(value, list):
                for item in value:
                    if isinstance(item, str):
                        actual.add(normalize_token(item))
        for key in ("description", "title"):
            value = node.get(key)
            if isinstance(value, str):
                prose.append(value)
                for match in op_pattern.findall(value):
                    actual.add(normalize_token(match))

    return actual, prose


def op_in_prose(op: str, prose: list[str]) -> bool:
    """Fallback match for descriptions that spell out operation names."""
    for alias in op_aliases(op):
        parts = [re.escape(part) for part in alias.split(".")]
        pattern = r"\b" + r"[._\-\s]*".join(parts) + r"\b"
        for text in prose:
            if re.search(pattern, text, re.IGNORECASE):
                return True
    return False


def find_page_mode_enums(schema: Any) -> tuple[list[str], list[str]]:
    """Find enum locations that contain all four page modes."""
    matches: list[str] = []
    all_enums: list[str] = []
    for path, node in walk_schema(schema):
        if not isinstance(node, dict):
            continue
        enum_value = node.get("enum")
        if not isinstance(enum_value, list):
            continue
        strings = [item for item in enum_value if isinstance(item, str)]
        if not strings:
            continue
        normalized = {item.lower() for item in strings}
        if normalized & PAGE_MODES:
            all_enums.append(f"{path}: {strings}")
        if PAGE_MODES.issubset(normalized):
            matches.append(f"{path}: {strings}")
    return matches, all_enums


def check_strict_objects(node: Any, path: str, errors: list[str]) -> None:
    if isinstance(node, dict):
        if isinstance(node.get("properties"), dict):
            if node.get("additionalProperties") is not False:
                errors.append(
                    f"{path}: object with properties must set "
                    '"additionalProperties": false'
                )
        for key, value in node.items():
            if key in ("properties", "patternProperties", "$defs", "definitions"):
                if isinstance(value, dict):
                    for child_key, child_value in value.items():
                        check_strict_objects(
                            child_value, f"{path}.{key}.{child_key}", errors
                        )
            else:
                check_strict_objects(value, f"{path}.{key}", errors)
    elif isinstance(node, list):
        for index, value in enumerate(node):
            check_strict_objects(value, f"{path}[{index}]", errors)


def check_root_schema(name: str, tool: dict[str, Any], errors: list[str]) -> dict[str, Any] | None:
    schema = tool.get("inputSchema")
    if isinstance(schema, str):
        try:
            schema = json.loads(schema)
        except json.JSONDecodeError as exc:
            errors.append(
                f"{name}: inputSchema string is not valid JSON ({exc.msg} at char {exc.pos})"
            )
            return None
    if not isinstance(schema, dict):
        errors.append(f"{name}: inputSchema must be a JSON object schema")
        return None

    schema_type = schema.get("type")
    if schema_type != "object":
        errors.append(f'{name}: inputSchema.type must be "object", got {schema_type!r}')

    props = schema.get("properties")
    if not isinstance(props, dict) or not props:
        errors.append(f"{name}: inputSchema.properties must be a non-empty object")
        props = {}

    required = schema.get("required")
    if required is None:
        errors.append(f'{name}: inputSchema must declare "required" (use [] if none)')
    elif not isinstance(required, list) or not all(isinstance(r, str) for r in required):
        errors.append(f"{name}: inputSchema.required must be an array of strings")
    else:
        unknown = [item for item in required if item not in props]
        if unknown:
            errors.append(
                f"{name}: required properties missing from properties: "
                + ", ".join(repr(item) for item in unknown)
            )

    if schema.get("additionalProperties") is not False:
        errors.append(
            f'{name}: inputSchema.additionalProperties must be false (strict object)'
        )

    return schema


def validate_tools(raw: Any, errors: list[str]) -> list[str]:
    """Validate the decoded tools JSON array. Returns informational notes."""
    notes: list[str] = []
    if not isinstance(raw, list):
        errors.append(
            "tools JSON must be a JSON array of tool definitions, got "
            f"{type(raw).__name__}"
        )
        return notes

    names = [tool.get("name") if isinstance(tool, dict) else None for tool in raw]
    expected = {"observe", "apply"}
    present = {name for name in names if isinstance(name, str)}
    missing = sorted(expected - present)
    extra = sorted(present - expected)
    duplicates = sorted({name for name in names if isinstance(name, str) and names.count(name) > 1})

    if missing:
        errors.append("missing required tools: " + ", ".join(missing))
    if extra:
        errors.append("extra tools in public --tools array: " + ", ".join(extra))
    if duplicates:
        errors.append("duplicate tool definitions: " + ", ".join(duplicates))
    if len(raw) != 2:
        errors.append(
            f"--tools must contain exactly 2 tools (observe, apply), got {len(raw)}"
        )
    if errors:
        return notes

    by_name = {tool["name"]: tool for tool in raw if isinstance(tool, dict)}
    for name in ("observe", "apply"):
        tool = by_name[name]
        if not isinstance(tool.get("description"), str) or not tool["description"].strip():
            errors.append(f"{name}: description must be a non-empty string")

    observe_schema = check_root_schema("observe", by_name["observe"], errors)
    apply_schema = check_root_schema("apply", by_name["apply"], errors)
    if observe_schema is None or apply_schema is None:
        return notes

    check_strict_objects(observe_schema, "observe.inputSchema", errors)
    check_strict_objects(apply_schema, "apply.inputSchema", errors)

    # Page modes must appear as an enum in observe.
    mode_matches, mode_enums = find_page_mode_enums(observe_schema)
    if not mode_matches:
        detail = (
            "candidate mode enums: " + "; ".join(mode_enums)
            if mode_enums
            else "no enum containing page modes found"
        )
        errors.append(
            "observe: page mode enum must include all of "
            + ", ".join(sorted(PAGE_MODES))
            + f" ({detail})"
        )
    else:
        notes.append("observe page modes enum found at " + mode_matches[0])

    # Apply must require an ordered operation list.
    apply_props = apply_schema.get("properties", {})
    required = apply_schema.get("required", [])
    plan_key = next((key for key in PLAN_KEYS if key in apply_props), None)
    if plan_key is None:
        errors.append(
            "apply: schema must define an ordered operation list property named one of "
            + ", ".join(PLAN_KEYS)
        )
    else:
        plan_schema = apply_props.get(plan_key)
        if not isinstance(plan_schema, dict) or plan_schema.get("type") != "array":
            errors.append(f"apply: properties.{plan_key} must be an array schema")
        if plan_key not in required:
            errors.append(f'apply: required must include "{plan_key}"')

    # Optional plan metadata from TOOLING_PLAN.
    for key, expected_type in (
        ("dry_run", "boolean"),
        ("plan_id", "string"),
        ("observation_id", "string"),
        ("because", "string"),
    ):
        if key in apply_props and isinstance(apply_props[key], dict):
            if apply_props[key].get("type") != expected_type:
                errors.append(
                    f'apply: properties.{key} must have type "{expected_type}"'
                )

    # Operation coverage across enum/const declarations and descriptions.
    actual_ops, prose = collect_apply_op_literals(apply_schema)
    tool_prose = [by_name["apply"].get("description", "")]
    all_prose = prose + tool_prose
    missing_ops: list[str] = []
    prose_matches: list[str] = []
    for op in all_required_ops():
        aliases = op_aliases(op)
        if aliases & actual_ops:
            continue
        if op_in_prose(op, all_prose):
            prose_matches.append(op)
            continue
        missing_ops.append(op)

    if missing_ops:
        errors.append(
            "apply: missing operation coverage in enum/descriptions: "
            + ", ".join(missing_ops)
        )
    else:
        notes.append(
            f"apply operation coverage complete ({len(all_required_ops())} operations"
            + (f", {len(prose_matches)} matched from descriptions" if prose_matches else "")
            + ")"
        )

    errors_before_ops = len(errors)
    if not errors_before_ops:
        item_info = []
        if plan_key and isinstance(apply_props.get(plan_key), dict):
            items = apply_props[plan_key].get("items")
            if isinstance(items, dict) and isinstance(items.get("properties"), dict):
                op_field = next(
                    (key for key in OP_FIELD_KEYS if key in items["properties"]), None
                )
                if op_field is None:
                    errors.append(
                        f"apply: properties.{plan_key}.items must expose an operation "
                        f"field ({', '.join(OP_FIELD_KEYS)})"
                    )
                else:
                    if op_field not in (items.get("required") or []):
                        errors.append(
                            f'apply: properties.{plan_key}.items.required must include '
                            f'"{op_field}"'
                        )
                    item_info.append(op_field)
        if item_info:
            notes.append(f"apply operation item requires {item_info[0]!r}")

    return notes


def load_tools(args: argparse.Namespace, errors: list[str]) -> Any | None:
    if args.tools_json:
        path = Path(args.tools_json)
        if not path.is_file():
            errors.append(f"tools JSON file not found: {path}")
            return None
        try:
            text = path.read_text(encoding="utf-8")
        except OSError as exc:
            errors.append(f"could not read {path}: {exc}")
            return None
        source = str(path)
    else:
        binary = Path(args.binary).resolve()
        if not binary.exists():
            errors.append(
                f"binary not found: {binary}. Build it or pass --tools-json <file>."
            )
            return None
        if not binary.is_file():
            errors.append(f"binary path is not a file: {binary}")
            return None
        try:
            proc = subprocess.run(
                [str(binary), "--tools"],
                capture_output=True,
                text=True,
                timeout=args.timeout,
                check=False,
            )
        except (OSError, subprocess.TimeoutExpired) as exc:
            errors.append(f"failed to run {binary} --tools: {exc}")
            return None
        if proc.returncode != 0:
            detail = (proc.stderr or proc.stdout).strip()
            errors.append(
                f"{binary} --tools exited {proc.returncode}"
                + (f": {detail}" if detail else "")
            )
            return None
        text = proc.stdout
        source = f"{binary} --tools"

    try:
        raw = json.loads(text)
    except json.JSONDecodeError as exc:
        errors.append(
            f"invalid JSON from {source}: {exc.msg} at line {exc.lineno}, "
            f"column {exc.colno}"
        )
        return None
    return raw


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Validate Ardia Companion observe/apply tool contract JSON."
    )
    parser.add_argument(
        "binary",
        nargs="?",
        default="./ardia-companion-bin",
        help="companion binary to run with --tools (default: ./ardia-companion-bin)",
    )
    parser.add_argument(
        "--tools-json",
        metavar="FILE",
        help="validate a saved --tools JSON file instead of running the binary",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=15.0,
        help="seconds to wait for <binary> --tools (default: 15)",
    )
    args = parser.parse_args(argv)

    errors: list[str] = []
    raw = load_tools(args, errors)
    notes: list[str] = []
    if raw is not None:
        notes = validate_tools(raw, errors)

    if errors:
        print("tool contract check: FAILED", file=sys.stderr)
        for message in errors:
            print(f"  - {message}", file=sys.stderr)
        print(
            "Fix the tool definitions in tools.blood, rebuild the binary, then rerun "
            "tool_contract_check.py. See TOOLING_PLAN.md for the expected contract.",
            file=sys.stderr,
        )
        return 1

    print("tool contract check: OK")
    for note in notes:
        print(f"  - {note}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
