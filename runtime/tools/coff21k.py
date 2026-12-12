#!/usr/bin/env python3
"""COFF helpers for the 21k binutils: symbol listing, archives, constructor
tables, memory images.

    coff21k.py syms FILE.o...           print "D name" / "U name" for globals
    coff21k.py ar LIB.a FILE.o...       write an archive that ld21k can search
    coff21k.py ctors OUT.c FILE.o|LIB.a...
                                        write a C table of the __sti__* static
                                        initialisers defined in the inputs
    coff21k.py dump PROG.exe [SECTION...]
                                        print the memory image of a linked
                                        program, one word a line:
                                          "ADDR i VALUE"  48-bit instruction
                                          "ADDR d VALUE"  32-bit data word
                                          "ADDR s NAME"   global symbol
                                        (hex addresses and values); with
                                        SECTIONs, only those are printed

ld21k reads a System V style archive whose symbol directory ("/" member) holds
host-endian 32-bit words, so GNU ar's big-endian directory does not work; this
writes little-endian words to match the x86 build of ld21k.
"""
import struct
import sys
from pathlib import Path

C_EXT = 2
ARMAG = b"!<arch>\n"


def coff_symbols(data):
    """Yield (name, defined) for each external symbol in a COFF object."""
    _magic, _nscns, _time, symptr, nsyms, _opthdr, _flags = struct.unpack_from("<HHIIIHH", data, 0)
    strtab = symptr + nsyms * 18
    i = 0
    while i < nsyms:
        off = symptr + i * 18
        raw = data[off:off + 8]
        _value, scnum, _type, sclass, numaux = struct.unpack_from("<IhHBB", data, off + 8)
        if raw[:4] == b"\0\0\0\0":
            (stroff,) = struct.unpack_from("<I", raw, 4)
            end = data.index(b"\0", strtab + stroff)
            name = data[strtab + stroff:end].decode()
        else:
            name = raw.rstrip(b"\0").decode()
        if sclass == C_EXT:
            yield name, scnum != 0
        i += 1 + numaux


# Section flags (include/scnhdr.h in the binutils).
SEC_PM = 0x1
SEC_DM = 0x2
SEC_32 = 0x20


def sections(data):
    """Yield (name, address, flags, contents) for each section of a COFF file."""
    _magic, nscns, _time, _symptr, _nsyms, opthdr, _flags = struct.unpack_from("<HHIIIHH", data, 0)
    for i in range(nscns):
        raw, _paddr, vaddr, size, scnptr, *_rest, flags = struct.unpack_from(
            "<8sIIIIIIHHI", data, 20 + opthdr + 40 * i)
        yield raw.rstrip(b"\0").decode(), vaddr, flags, data[scnptr:scnptr + size] if scnptr else b""


def section_words(flags, body):
    """The (kind, value) words of a section's contents.

    Instructions are 6 bytes, big-endian.  Data in a 32-bit wide program
    memory section is 6 bytes too, the value in the top four; data memory
    words are 5 bytes, the value in the top four (the low byte is the 40-bit
    extension)."""
    if flags & SEC_PM:
        for i in range(0, len(body) - 5, 6):
            v = int.from_bytes(body[i:i + 6], "big")
            yield ("d", v >> 16) if flags & SEC_32 else ("i", v)
    elif flags & SEC_DM:
        for i in range(0, len(body) - 4, 5):
            yield "d", int.from_bytes(body[i:i + 5], "big") >> 8


def global_symbols(data):
    """Yield (name, value) for each defined external symbol."""
    _magic, _nscns, _time, symptr, nsyms, _opthdr, _flags = struct.unpack_from("<HHIIIHH", data, 0)
    strtab = symptr + nsyms * 18
    i = 0
    while i < nsyms:
        off = symptr + i * 18
        raw = data[off:off + 8]
        value, scnum, _type, sclass, numaux = struct.unpack_from("<IhHBB", data, off + 8)
        if raw[:4] == b"\0\0\0\0":
            (stroff,) = struct.unpack_from("<I", raw, 4)
            name = data[strtab + stroff:data.index(b"\0", strtab + stroff)].decode()
        else:
            name = raw.rstrip(b"\0").decode()
        if sclass == C_EXT and scnum > 0:
            yield name, value
        i += 1 + numaux


def dump(path, only):
    data = Path(path).read_bytes()
    for name, value in sorted(global_symbols(data), key=lambda s: s[1]):
        print(f"{value:06x} s {name}")
    for name, addr, flags, body in sections(data):
        if only and name not in only:
            continue
        for n, (kind, v) in enumerate(section_words(flags, body)):
            print(f"{addr + n:06x} i {v:012x}" if kind == "i" else f"{addr + n:06x} d {v:08x}")


def archive_members(data):
    """Yield (name, bytes) for each member of an archive, skipping the directory."""
    pos = len(ARMAG)
    while pos + 60 <= len(data):
        hdr = data[pos:pos + 60]
        name = hdr[:16].decode().rstrip()
        size = int(hdr[48:58].decode())
        body = data[pos + 60:pos + 60 + size]
        if name != "/":
            yield name.rstrip("/"), body
        pos += 60 + size + (size & 1)


def objects(paths):
    for p in paths:
        data = Path(p).read_bytes()
        if data.startswith(ARMAG):
            yield from archive_members(data)
        else:
            yield p, data


def ar_header(name, size):
    hdr = f"{name:<16}{0:<12}{0:<6}{0:<6}{644:<8}{size:<10}`\n".encode()
    assert len(hdr) == 60
    return hdr


def write_archive(out, paths):
    members = []
    for p in paths:
        data = Path(p).read_bytes()
        name = Path(p).name[:15] + "/"
        defs = [n for n, d in coff_symbols(data) if d]
        members.append((name, data, defs))
    names = b"".join(n.encode() + b"\0" for _, _, defs in members for n in defs)
    count = sum(len(defs) for _, _, defs in members)
    dir_size = 4 + 4 * count + len(names)
    pos = len(ARMAG) + 60 + dir_size + (dir_size & 1)
    offsets = []
    for name, data, defs in members:
        offsets += [pos] * len(defs)
        pos += 60 + len(data) + (len(data) & 1)
    directory = struct.pack(f"<I{count}I", count, *offsets) + names
    with open(out, "wb") as f:
        f.write(ARMAG + ar_header("/", dir_size) + directory)
        if dir_size & 1:
            f.write(b"\n")
        for name, data, _ in members:
            f.write(ar_header(name, len(data)) + data)
            if len(data) & 1:
                f.write(b"\n")


def write_ctors(out, paths):
    # Assembler names carry one leading underscore more than the C names.
    stis = sorted({n[1:] for _, data in objects(paths)
                   for n, d in coff_symbols(data) if d and n.startswith("___sti__")})
    lines = ["/* Generated by coff21k.py: static initialisers to run before main. */",
             "typedef void (*__sharc_pfv)(void);"]
    lines += [f"extern void {n}(void);" for n in stis]
    lines.append("__sharc_pfv __sharc_ctors[] = {")
    lines += [f"  {n}," for n in stis]
    lines += ["  0", "};", ""]
    Path(out).write_text("\n".join(lines))


def main():
    cmd, args = sys.argv[1], sys.argv[2:]
    if cmd == "syms":
        for name, data in objects(args):
            for n, d in coff_symbols(data):
                print("D" if d else "U", n)
    elif cmd == "ar":
        write_archive(args[0], args[1:])
    elif cmd == "ctors":
        write_ctors(args[0], args[1:])
    elif cmd == "dump":
        dump(args[0], set(args[1:]))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
