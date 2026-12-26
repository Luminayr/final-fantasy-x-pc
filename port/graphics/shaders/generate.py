#!/usr/bin/env python3
"""Makes the committed shaders in generated/ from the GLSL sources in this folder.

Only needed after a change of *.comp, *.vert, *.frag, *.glsl, gs_pixel.h or gs_state.h; a normal build uses the results. Needs glslc (shaderc) and
spirv-cross. For every shader:
  NAME.spv.h    SPIR-V for Vulkan
  NAME.msl.h    source for Metal
  NAME.hlsl.h   source for Direct3D 12, shader model 5.1, compiled by the program with d3dcompiler_47.dll, part of Windows
"""
import pathlib
import subprocess
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
NOTE = "/* Made by shaders/generate.py from {}. Do not edit. */\n"


def run(*command):
    subprocess.run([str(c) for c in command], check=True)


def as_text(source, kind, text):
    name = source.stem
    lines = [line.replace("\\", "\\\\").replace('"', '\\"') for line in text.splitlines()]
    body = "".join(f'    "{line}\\n"\n' for line in lines)
    return NOTE.format(source.name) + f"static const char {name}_{kind}[] =\n{body}    ;\n"


def main():
    out = HERE / "generated"
    out.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        folder = pathlib.Path(folder)
        for source in sorted(p for p in HERE.iterdir() if p.suffix in (".comp", ".vert", ".frag")):
            name = source.stem
            spirv, metal, text = folder / "a.spv", folder / "metal.spv", folder / "a.txt"
            run("glslc", "--target-env=vulkan1.0", source, "-o", spirv)
            run("glslc", "--target-env=vulkan1.0", "-DFOR_METAL", source, "-o", metal)
            words = memoryview(spirv.read_bytes()).cast("I")
            rows = [", ".join(f"0x{w:08X}" for w in words[i:i + 10]) for i in range(0, len(words), 10)]
            (out / f"{name}.spv.h").write_text(
                NOTE.format(source.name) + f"static const unsigned int {name}_spv[] = {{\n    " + ",\n    ".join(rows) + ",\n};\n")
            run("spirv-cross", metal, "--msl", "--msl-version", "20100", "--msl-decoration-binding", "--output", text)
            (out / f"{name}.msl.h").write_text(as_text(source, "msl", text.read_text()))
            run("spirv-cross", spirv, "--hlsl", "--shader-model", "51", "--output", text)
            (out / f"{name}.hlsl.h").write_text(as_text(source, "hlsl", text.read_text()))


if __name__ == "__main__":
    main()
