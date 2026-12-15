import sys
import struct
from pathlib import Path

def pack_shaders(input_dir: Path, extensions: list[str], output_file: Path):
    files = sorted(f for ext in extensions for f in input_dir.glob(f"*{ext}"))
    output_file.parent.mkdir(parents=True, exist_ok=True)

    with open(output_file, "wb") as out:
        out.write(b"SHDR")
        out.write(struct.pack("<I", len(files)))

        for f in files:
            name_bytes = f.stem.encode("utf-8")
            bytecode = f.read_bytes()

            out.write(struct.pack("<I", len(name_bytes)))
            out.write(name_bytes)
            out.write(struct.pack("<I", len(bytecode)))
            out.write(bytecode)

    print(f"Packed {len(files)} shaders into {output_file}")

if __name__ == "__main__":
    int_shader_dir = Path(sys.argv[1])
    out_asset_dir = Path(sys.argv[2])

    pack_shaders(int_shader_dir, [".spv"], out_asset_dir / "shaders_vulkan.pack")
    pack_shaders(int_shader_dir, [".dxbc"], out_asset_dir / "shaders_d3d11.pack")
    pack_shaders(int_shader_dir, [".vert", ".frag"], out_asset_dir / "shaders_opengl.pack")
