#!/usr/bin/env python3
"""ATEL Bytecode-to-C Pseudocode Decompiler & Symbolic Name Dictionary.

Converts disassembled ATEL VM instructions (from `ffx --atel-debug` `disasm`)
into readable C-like pseudocode with symbolic variable names, known FFX event
names, and jump labels. Zero third-party dependencies.
"""

from typing import Dict, List, Optional, Tuple

# Known FFX SaveData / Event / Flag symbolic names (byte offsets in SaveData / common)
KNOWN_SYMBOLS: Dict[Tuple[str, int], str] = {
    ("save", 0x0000): "story_progress",
    ("save", 0x0002): "current_room_id",
    ("save", 0x0004): "current_spawn_point",
    ("save", 0x0006): "last_room_id",
    ("save", 0x0008): "last_spawn_point",
    ("save", 0x000C): "play_time_frames",
    ("save", 0x0010): "gil",
    ("save", 0x0014): "battle_count",
    ("save", 0x0024): "al_bhed_primers_mask",
    ("save", 0x0050): "party_formation_0",
    ("save", 0x0051): "party_formation_1",
    ("save", 0x0052): "party_formation_2",
    ("save", 0x0060): "airship_unlocked",
    ("save", 0x00C8): "lightning_dodges_total",
    ("save", 0x00CA): "lightning_dodges_streak",
}

KNOWN_EVENTS: Dict[int, str] = {
    0: "boot_room",
    1: "dev_debug_menu",
    19: "besaid_dock",
    20: "besaid_beach",
    23: "new_game_intro",
    41: "besaid_village",
    48: "baaj_temple_underwater",
    100: "kilika_port",
    115: "miihen_highroad_south",
    116: "miihen_highroad_central",
    127: "miihen_travel_agency",
    132: "dream_zanarkand_intro",
    205: "bevelle_wedding_altar",
    207: "bevelle_wedding_escape",
    223: "calm_lands",
    290: "remiem_temple",
    322: "airship_bridge",
    347: "blitzball_stadium",
    348: "squaresoft_logo",
    349: "title_screen",
    355: "blitzball_tutorial",
    368: "dream_zanarkand_overpass",
}

BINARY_OPS: Dict[int, str] = {
    0x01: "||",
    0x02: "&&",
    0x03: "|",
    0x04: "^",
    0x05: "&",
    0x06: "==",
    0x07: "!=",
    0x08: ">u",
    0x09: "<u",
    0x0A: ">",
    0x0B: "<",
    0x0C: ">=u",
    0x0D: "<=u",
    0x0E: ">=",
    0x0F: "<=",
    0x10: "bit",
    0x11: "!bit",
    0x12: "<<",
    0x13: ">>",
    0x14: "+",
    0x15: "-",
    0x16: "*",
    0x17: "/",
    0x18: "%",
}

UNARY_OPS: Dict[int, str] = {
    0x19: "!",
    0x1A: "-",
    0x1C: "~",
}


def resolve_var_name(var_idx: int, user_syms: Optional[Dict[str, str]] = None) -> str:
    if user_syms:
        key = f"var_{var_idx}"
        if key in user_syms:
            return user_syms[key]
        hkey = f"0x{var_idx:X}"
        if hkey in user_syms:
            return user_syms[hkey]
    if ("save", var_idx) in KNOWN_SYMBOLS:
        return f"save.{KNOWN_SYMBOLS[('save', var_idx)]}"
    return f"var[0x{var_idx:02X}]"


def decompile_instructions(
    instructions: List[dict],
    natives: Dict[int, str],
    user_syms: Optional[Dict[str, str]] = None,
) -> List[dict]:
    """Decompile a list of ATEL disasm instruction dicts into C-like lines.

    Returns a list of dicts:
      {"pc": int, "is_pc": bool, "label": Optional[str], "code": str, "comment": str}
    """
    jump_targets = set()
    for ins in instructions:
        jt = ins.get("jump_target")
        if jt is not None:
            jump_targets.add(jt)

    stack: List[str] = []
    out: List[dict] = []

    def pop_expr(default: str = "arg") -> str:
        return stack.pop() if stack else default

    def emit(pc: int, is_pc: bool, code: str, comment: str = "") -> None:
        lbl = f"L_{pc:04X}" if pc in jump_targets else None
        out.append({"pc": pc, "is_pc": is_pc, "label": lbl, "code": code, "comment": comment})

    for ins in instructions:
        pc = ins["pc"]
        op = ins["op"]
        arg = ins.get("arg", 0)
        is_pc = bool(ins.get("is_pc", False))

        # If this PC is a jump target and we haven't emitted a line for it, ensure label attaches.
        if op == 0x00 or op in (0x1D, 0x1E, 0x76):
            if pc in jump_targets or is_pc:
                emit(pc, is_pc, "/* nop */")
            continue

        if op in BINARY_OPS:
            rhs = pop_expr("rhs")
            lhs = pop_expr("lhs")
            sym = BINARY_OPS[op]
            stack.append(f"({lhs} {sym} {rhs})")
            if is_pc:
                emit(pc, True, f"/* eval {stack[-1]} */")
            continue

        if op in UNARY_OPS:
            x = pop_expr("x")
            stack.append(f"({UNARY_OPS[op]}{x})")
            if is_pc:
                emit(pc, True, f"/* eval {stack[-1]} */")
            continue

        if op == 0x2D:  # PUSHII
            val = ins.get("const_int", arg)
            stack.append(str(val))
            if is_pc:
                emit(pc, True, f"/* push {val} */")
            continue

        if op == 0x2E:  # PUSHI (signed 16-bit immediate)
            sval = arg - 0x10000 if arg >= 0x8000 else arg
            stack.append(str(sval))
            if is_pc:
                emit(pc, True, f"/* push {sval} */")
            continue

        if op == 0x2F:  # PUSHIF
            val = ins.get("const_float", arg)
            stack.append(f"{val}f")
            if is_pc:
                emit(pc, True, f"/* push {val}f */")
            continue

        if op == 0x75:  # PUSH_CONST
            stack.append(f"const_{arg}")
            continue

        if op == 0x1F:  # PUSHV
            stack.append(resolve_var_name(arg, user_syms))
            continue

        if op == 0x22:  # PUSHAR
            idx = pop_expr("i")
            stack.append(f"{resolve_var_name(arg, user_syms)}[{idx}]")
            continue

        if op == 0x26:  # PUSHF
            stack.append(f"flag[0x{arg:02X}]")
            continue

        if op == 0x27:  # PUSHREF
            stack.append(f"&{resolve_var_name(arg, user_syms)}")
            continue

        if op == 0x28:
            stack.append("r0")
            continue
        if op == 0x29:
            stack.append("r1")
            continue
        if op == 0x2B:  # DUP
            top = stack[-1] if stack else "top"
            stack.append(top)
            continue

        if 0x67 <= op <= 0x6A:  # PUSH_I0..3
            stack.append(f"i{op - 0x67}")
            continue
        if 0x6B <= op <= 0x74:  # PUSH_F0..9
            stack.append(f"f{op - 0x6B}")
            continue

        # Assignments & side-effecting statements
        if op in (0x20, 0x21):  # POPV / POPV_KEEP
            val = pop_expr("val")
            vname = resolve_var_name(arg, user_syms)
            emit(pc, is_pc, f"{vname} = {val};")
            if op == 0x21:
                stack.append(vname)
            continue

        if op in (0x23, 0x24):  # POPAR / POPAR_KEEP
            val = pop_expr("val")
            idx = pop_expr("i")
            vname = f"{resolve_var_name(arg, user_syms)}[{idx}]"
            emit(pc, is_pc, f"{vname} = {val};")
            if op == 0x24:
                stack.append(vname)
            continue

        if op == 0x25:  # POPF
            val = pop_expr("val")
            emit(pc, is_pc, f"flag[0x{arg:02X}] = {val};")
            continue

        if op == 0x2A:
            emit(pc, is_pc, f"r0 = {pop_expr('val')};")
            continue
        if op == 0x2C:
            emit(pc, is_pc, f"r1 = {pop_expr('val')};")
            continue

        if 0x59 <= op <= 0x5C:  # POP_I0..3
            emit(pc, is_pc, f"i{op - 0x59} = {pop_expr('val')};")
            continue
        if 0x5D <= op <= 0x66:  # POP_F0..9
            emit(pc, is_pc, f"f{op - 0x5D} = {pop_expr('val')};")
            continue

        # Control flow
        if op in (0x30, 0x55):  # JMP / POP_JMP
            if op == 0x55 and stack:
                stack.pop()
            jt = ins.get("jump_target")
            tgt = f"L_{jt:04X}" if jt is not None else f"target_{arg}"
            emit(pc, is_pc, f"goto {tgt};")
            continue

        if op in (0x31, 0x56):  # JNZ / POP_JNZ
            cond = pop_expr("cond")
            jt = ins.get("jump_target")
            tgt = f"L_{jt:04X}" if jt is not None else f"target_{arg}"
            emit(pc, is_pc, f"if ({cond}) goto {tgt};")
            continue

        if op in (0x32, 0x57):  # JZ / POP_JZ
            cond = pop_expr("cond")
            jt = ins.get("jump_target")
            tgt = f"L_{jt:04X}" if jt is not None else f"target_{arg}"
            emit(pc, is_pc, f"if (!({cond})) goto {tgt};")
            continue

        if op == 0x33:  # GOSUB
            emit(pc, is_pc, f"sub_{arg:04X}();")
            continue

        if op == 0x34:  # RET
            emit(pc, is_pc, "return;")
            continue

        if op in (0x35, 0x58):  # CALL / CALLF (native function)
            fname = natives.get(arg, f"Native_{arg:04X}")
            call_args = list(stack)
            stack.clear()
            arglist = ", ".join(call_args)
            if op == 0x58:
                emit(pc, is_pc, f"{fname}({arglist});", f"0x{arg:04X}")
            else:
                # CALL often returns a value in r0 or on stack; emit call and keep result expr
                emit(pc, is_pc, f"r0 = {fname}({arglist});", f"0x{arg:04X}")
                stack.append("r0")
            continue

        if op in (0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B):
            req_names = {
                0x36: "req", 0x37: "req_start_wait", 0x38: "req_end_wait",
                0x39: "preq", 0x3A: "preq_start_wait", 0x3B: "preq_end_wait",
            }
            call_args = list(stack)
            stack.clear()
            emit(pc, is_pc, f"{req_names[op]}(entry=0x{arg:02X}{', ' + ', '.join(call_args) if call_args else ''});")
            continue

        if op in (0x3C, 0x3D, 0x3E, 0x3F, 0x54):
            end_names = {0x3C: "return; // END", 0x3D: "return; // END_RET",
                         0x3E: "halt_all();", 0x3F: "halt_all(); return;", 0x54: "halt();"}
            emit(pc, is_pc, end_names[op])
            stack.clear()
            continue

        if op == 0x40:
            emit(pc, is_pc, "/* BRK */")
            continue

        if op in (0x77, 0x78):
            emit(pc, is_pc, f"wait_signal(0x{arg:04X});")
            continue

        if op == 0x79:
            emit(pc, is_pc, f"set_sys_entry(0x{arg:04X});")
            continue

        # Fallback for any remaining opcode
        emit(pc, is_pc, f"op_0x{op:02X}({f'0x{arg:04X}' if ins.get('has_arg') else ''});")

    return out
