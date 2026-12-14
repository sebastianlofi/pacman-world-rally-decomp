"""Minimal i386 COFF object reader / writer for port/winlink.py (from the decomp's scripts/relink/coff.py,
so that the Windows link needs nothing outside this repository).

Reader: Obj(path) -> .sections (list of Section), .symbols (dict raw index -> Symbol, aux entries
skipped but kept on the symbol). Writer: ObjWriter collects sections, symbols and relocations and
writes a COFF object that MSVC 7.1 link.exe accepts.
"""
import struct

# section characteristics
CODE = 0x60000020          # CNT_CODE | MEM_EXECUTE | MEM_READ
RDATA = 0x40000040         # CNT_INITIALIZED_DATA | MEM_READ
DATA = 0xC0000040          # CNT_INITIALIZED_DATA | MEM_READ | MEM_WRITE
BSS = 0xC0000080           # CNT_UNINITIALIZED_DATA | MEM_READ | MEM_WRITE
LNK_COMDAT = 0x1000
LNK_REMOVE = 0x800
LNK_INFO = 0x200
ALIGN = {1: 0x100000, 2: 0x200000, 4: 0x300000, 8: 0x400000, 16: 0x500000, 32: 0x600000, 64: 0x700000,
         4096: 0xD00000}

REL_DIR32 = 0x06
REL_DIR32NB = 0x07
REL_SECTION = 0x0A
REL_SECREL = 0x0B
REL_REL32 = 0x14

SEL_NODUPLICATES, SEL_ANY, SEL_SAME_SIZE, SEL_EXACT, SEL_ASSOCIATIVE, SEL_LARGEST = 1, 2, 3, 4, 5, 6


def align_of(ch):
    a = (ch >> 20) & 0xF
    return 1 << (a - 1) if a else 16


class Section:
    def __init__(self, index, name, ch, data, relocs, uninit_size=0):
        self.index = index          # 1-based
        self.name = name
        self.ch = ch
        self.data = data            # bytes (b"" for uninitialised)
        self.relocs = relocs        # list of (offset, symbol raw index, type)
        self.size = uninit_size or len(data)
        self.comdat = None          # (selection, associated section number) from the section symbol aux


class Symbol:
    def __init__(self, index, name, value, sec, typ, cls, aux):
        self.index, self.name, self.value, self.sec, self.type, self.cls, self.aux = index, name, value, sec, typ, cls, aux

    @property
    def is_func(self):
        return self.type == 0x20


class Obj:
    def __init__(self, path):
        self.path = path
        d = open(path, "rb").read()
        mach, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", d, 0)
        assert mach == 0x14C, path
        strtab = symptr + 18 * nsym

        def longname(raw):
            if raw[:4] == b"\0\0\0\0":
                off = struct.unpack_from("<I", raw, 4)[0]
                return d[strtab + off:d.find(b"\0", strtab + off)].decode("latin1")
            return raw.rstrip(b"\0").decode("latin1")

        self.sections = []
        for i in range(nsec):
            o = 20 + optsz + 40 * i
            raw = d[o:o + 8]
            name = raw.rstrip(b"\0").decode("latin1")
            if name.startswith("/"):
                off = int(name[1:])
                name = d[strtab + off:d.find(b"\0", strtab + off)].decode("latin1")
            _, _, rsz, rptr, relptr, _, nrel, _, ch = struct.unpack_from("<IIIIIIHHI", d, o + 8)
            rel = [struct.unpack_from("<IIH", d, relptr + 10 * k) for k in range(nrel)]
            if ch & 0x80:   # uninitialised
                self.sections.append(Section(i + 1, name, ch, b"", rel, uninit_size=rsz))
            else:
                self.sections.append(Section(i + 1, name, ch, d[rptr:rptr + rsz], rel))
        self.symbols = {}
        i = 0
        while i < nsym:
            o = symptr + 18 * i
            name = longname(d[o:o + 8])
            val, sec, typ, cls, naux = struct.unpack_from("<IhHBB", d, o + 8)
            aux = d[o + 18:o + 18 + 18 * naux]
            s = Symbol(i, name, val, sec, typ, cls, aux)
            self.symbols[i] = s
            if cls == 3 and naux == 1 and sec > 0 and val == 0:
                ln, nr, nl, cs, num, sel = struct.unpack_from("<IHHIHB", aux, 0)
                if self.sections[sec - 1].ch & LNK_COMDAT and self.sections[sec - 1].comdat is None:
                    self.sections[sec - 1].comdat = (sel, num)
            i += 1 + naux

    def section_symbols(self, secno):
        return [s for s in self.symbols.values() if s.sec == secno]


class ObjWriter:
    """Build a COFF object. add_section() returns the 1-based section number; add_symbol() returns
    the symbol index for relocations. Section symbols (with COMDAT aux) are written by add_section."""

    def __init__(self):
        self.secs = []      # dicts
        self.syms = []      # (name, value, sec, type, cls, aux bytes)
        self.strtab = bytearray(b"\0\0\0\0")
        self._strs = {}

    def _name(self, name, limit=8):
        b = name.encode("latin1")
        if len(b) <= limit:
            return b.ljust(8, b"\0")
        if name not in self._strs:
            self._strs[name] = len(self.strtab)
            self.strtab += b + b"\0"
        return self._strs[name]

    def add_section(self, name, ch, data=b"", uninit_size=0, comdat=None, align=None):
        """comdat = (selection, associated section number or 0)."""
        if align is not None:
            ch = (ch & ~0xF00000) | ALIGN[align]
        if comdat:
            ch |= LNK_COMDAT
        n = len(self.secs) + 1
        self.secs.append(dict(name=name, ch=ch, data=bytes(data), size=uninit_size or len(data),
                              uninit=bool(uninit_size), relocs=[], comdat=comdat))
        # section symbol with aux record (length, relocs, linenumbers, checksum, number, selection)
        sel, assoc = comdat if comdat else (0, 0)
        aux = struct.pack("<IHHIHB3x", uninit_size or len(data), 0, 0, 0, assoc, sel)
        idx = self._sym(name, 0, n, 0, 3, aux)
        self.secs[-1]["symidx"] = idx
        return n

    def _sym(self, name, value, sec, typ, cls, aux=b""):
        idx = sum(1 + len(s[5]) // 18 for s in self.syms)
        self.syms.append((name, value, sec, typ, cls, aux))
        return idx

    def add_symbol(self, name, value=0, sec=0, func=False, cls=2):
        """sec 0 = undefined external, -1 = absolute, otherwise a section number. cls 2 = external,
        3 = static."""
        return self._sym(name, value, sec, 0x20 if func else 0, cls)

    def add_reloc(self, secno, offset, symidx, typ):
        self.secs[secno - 1]["relocs"].append((offset, symidx, typ))

    def write(self, path):
        nsec = len(self.secs)
        hdr_end = 20 + 40 * nsec
        body = bytearray()
        layout = []
        pos = hdr_end
        for s in self.secs:
            rptr = 0
            if not s["uninit"] and s["data"]:
                rptr = pos
                body += s["data"]
                pos += len(s["data"])
            relptr = 0
            if s["relocs"]:
                relptr = pos
                for off, si, typ in s["relocs"]:
                    body += struct.pack("<IIH", off, si, typ)
                pos += 10 * len(s["relocs"])
            layout.append((rptr, relptr))
        symptr = pos
        symbytes = bytearray()
        nsym = 0
        # patch the reloc counts into section symbol aux records
        nrel = {s["symidx"]: len(s["relocs"]) for s in self.secs}
        idx = 0
        for name, value, sec, typ, cls, aux in self.syms:
            nb = self._name(name)
            if isinstance(nb, int):
                nb = struct.pack("<II", 0, nb)
            if idx in nrel and aux:
                aux = aux[:4] + struct.pack("<H", min(nrel[idx], 0xFFFF)) + aux[6:]
            symbytes += nb + struct.pack("<IhHBB", value & 0xFFFFFFFF, sec, typ, cls, len(aux) // 18) + aux
            idx += 1 + len(aux) // 18
            nsym = idx
        strtab = bytearray(self.strtab)
        struct.pack_into("<I", strtab, 0, len(strtab))
        out = bytearray(struct.pack("<HHIIIHH", 0x14C, nsec, 0, symptr, nsym, 0, 0))
        for s, (rptr, relptr) in zip(self.secs, layout):
            nb = self._name(s["name"])
            if isinstance(nb, int):
                nb = f"/{nb}".encode().ljust(8, b"\0")
            nrel_s = len(s["relocs"])
            assert nrel_s < 0xFFFF, "too many relocations in one section"
            out += nb + struct.pack("<IIIIIIHHI", 0, 0, s["size"], rptr, relptr, 0, nrel_s, 0, s["ch"])
        out += body + symbytes + strtab
        with open(path, "wb") as f:
            f.write(out)
