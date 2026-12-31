"""Build the zh-CN text layer only for the official GunRun 1.0.5 x64 release."""
from pathlib import Path
from hashlib import sha256
import json, os, re, struct, subprocess
from zipfile import ZipFile
import freetype
import pefile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
PRIVATE = Path(os.environ.get("SLUG_PRIVATE", ROOT / "slug-private")).resolve()
WORK = PRIVATE / "zh-build"
OUT = PRIVATE / "out" / "engine"
LLVM = Path(os.environ["SLUG_LLVM"])
ARCHIVE = PRIVATE / "GunRun-v1.0.5-Windows-x64.zip"
DIGEST = "e4505112582e9c8a33804ca23ec54e3849e0239f0afc8b73be4b494f9c9c92c3"
TITLES = ["mslug", "mslug2", "mslug2t", "mslugx", "mslug3", "mslug4", "mslug5", "ms6play", "metalslugxx"]


def language():
    raw = (ROOT / "launcher/recomp-common/i18n_zh_cn.h").read_text("utf8")
    words = dict(json.loads("[" + pair + "]") for pair in re.findall(r"^    \{(.*)\},$", raw, re.M))
    words.update(json.loads((HERE / "zh-CN.json").read_text("utf8")))
    for k, v in words.items():
        if sorted(re.findall(r"\{\d*\}", k)) != sorted(re.findall(r"\{\d*\}", v)):
            raise ValueError(f"Placeholder mismatch: {k}")
    return words


def catalog():
    words = language()
    font = freetype.Face(os.environ.get("GUNRUN_SC_FONT", "C:/Windows/Fonts/NotoSansSC-VF.ttf"))
    if font.family_name != b"Noto Sans SC":
        raise ValueError(font.family_name)
    if font.has_multiple_masters:
        font.set_var_design_coords([500])
    index = bytearray(2 * 65536)
    pairs, strings = bytearray(), bytearray()
    offset = 8 + len(index) + 8 * len(words)
    for key, value in sorted(words.items()):
        val = "".join(ch + ("\u200b" if ord(ch) >= 0x3000 else "") for ch in value)
        for string in (key, val):
            pairs += struct.pack("<I", offset + len(strings))
            strings += string.encode() + b"\0"
    characters = sorted(set("".join(words.values())) | {chr(i) for i in range(32, 127)} | set("·…éãÁóíúàçñêºÉ×–—"))
    atlas = bytearray(3600 * len(characters))
    for scale, start in enumerate((0, 120, 600, 1680), 1):
        font.set_pixel_sizes(0, scale * 10)
        for num, char in enumerate(characters):
            cp = ord(char)
            if not font.get_char_index(cp):
                raise ValueError("Missing character " + char)
            struct.pack_into("<H", index, cp * 2, num + 1)
            width, height = scale * 12, scale * 10
            cell = width if cp >= 0x3000 else width // 2
            font.load_char(char, freetype.FT_LOAD_RENDER)
            bm = font.glyph.bitmap
            data = bytes(bm.buffer)
            x = (cell - bm.width) // 2
            y = round(0.87 * height) - font.glyph.bitmap_top
            for r in range(bm.rows):
                if not 0 <= r + y < height:
                    continue
                left, right = max(0, -x), min(cell - x, bm.width)
                if left < right:
                    pos = num * 3600 + start + (r+y)*width + x + left
                    atlas[pos:pos+right-left] = data[r*bm.pitch+left:r*bm.pitch+right]
    print(len(words), "translations,", len(characters), "glyphs")
    return struct.pack("<II", len(words), offset + len(strings)) + index + pairs + strings + atlas


# The release includes the open-source menu's COFF symbols. Only substitute these
# two complete routines, never game code. Keep their existing ABI and entry RVAs.
ROUTINES = {"menuText": "_ZN6recomp4i18n2TrEPKc",
            "menuChars": "_ZNK6recomp4text6Canvas5CharsEfffPKcyNS0_5ColorE"}


def compile_menu():
    obj = WORK / "menu.obj"
    subprocess.run([LLVM/"clang++.exe", "-c", "-Os", "-ffunction-sections", "-std=c++17", HERE/"menu.cpp", "-o", obj], check=True)
    data = obj.read_bytes()
    machine, count, _, symbols, num, _, _ = struct.unpack_from("<HHIIIHH", data)
    if machine != 0x8664:
        raise ValueError("Expected Windows x64 COFF")
    strings = symbols + 18*num

    def string(at):
        return data[strings+at:data.index(b"\0", strings+at)].decode()

    sections = {}
    for i in range(count):
        name, _, _, size, off, rel, _, n, _, _ = struct.unpack_from("<8sIIIIIIHHI", data, 20 + i*40)
        name = name.rstrip(b"\0").decode()
        if name.startswith("/"):
            name = string(int(name[1:]))
        refs = []
        for j in range(n):
            loc, sym, kind = struct.unpack_from("<IIH", data, rel + 10*j)
            label = data[symbols+18*sym:symbols+18*sym+8].rstrip(b"\0").decode()
            refs.append((loc, label, kind))
        sections[name] = (data[off:off+size], refs)
    resources = catalog()
    offsets = {"zh": 0}
    for key in [".rdata", ".xdata$menuText", ".xdata$menuChars"]:
        resources += bytes(-len(resources) % 4)
        offsets[key] = len(resources)
        resources += sections[key][0]
    (WORK/"zh.bin").write_bytes(resources)
    return sections, offsets


def build(archive, title, sections, offsets):
    stock = WORK / (title + ".exe")
    stock.write_bytes(archive.read("GunRun/engine/" + stock.name))
    localized = OUT / (title + "-zh.exe")
    subprocess.run([LLVM/"llvm-objcopy.exe", "--add-section", ".zh=zh.bin",
                    "--set-section-flags", ".zh=alloc,load,readonly,data", stock, localized], cwd=WORK, check=True)
    lines = subprocess.check_output([LLVM/"llvm-nm.exe", localized], text=True).splitlines()
    addresses = {s[2]: int(s[0],16) for line in lines if len(s := line.split()) == 3 and s[1] == "T"}
    image = bytearray(localized.read_bytes())
    with pefile.PE(data=bytes(image), fast_load=True) as pe:
        resource = next(s for s in pe.sections if s.Name.rstrip(b"\0") == b".zh")
        if resource.Characteristics & 0xa0000000:
            raise ValueError("Language data must be read only")
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXCEPTION"]])
        unwind = {r.struct.BeginAddress: r.struct for r in pe.DIRECTORY_ENTRY_EXCEPTION}
        for name, symbol in ROUTINES.items():
            address = addresses[symbol] - pe.OPTIONAL_HEADER.ImageBase
            routine = unwind[address]
            code, refs = sections[".text$"+name]
            if len(code) > routine.EndAddress - address:
                raise ValueError("Menu routine exceeds its original span")
            offset = pe.get_offset_from_rva(address)
            image[offset:offset+len(code)] = code
            for loc, label, kind in refs:
                if kind != 4 or label not in ("zh", ".rdata"):
                    raise ValueError((name, loc, label, kind))
                addend, = struct.unpack_from("<i", code, loc)
                rel = resource.VirtualAddress + offsets[label] + addend - (address + loc + 4)
                struct.pack_into("<i", image, offset+loc, rel)
            struct.pack_into("<II", image, routine.get_file_offset()+4, address+len(code),
                             resource.VirtualAddress + offsets[".xdata$"+name])
        struct.pack_into("<I", image, pe.OPTIONAL_HEADER.get_field_absolute_offset("CheckSum"), 0)
    localized.write_bytes(image)
    print(localized.name, len(image), flush=True)


if __name__ == "__main__":
    if sha256(ARCHIVE.read_bytes()).hexdigest() != DIGEST:
        raise ValueError("Use the original GunRun v1.0.5 Windows x64 archive")
    WORK.mkdir(parents=True, exist_ok=True)
    OUT.mkdir(parents=True, exist_ok=True)
    sections, offsets = compile_menu()
    with ZipFile(ARCHIVE) as archive:
        for title in TITLES:
            build(archive, title, sections, offsets)
