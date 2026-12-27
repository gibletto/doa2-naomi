"""The game's id for netplay: a hash of every file that shapes how the fight plays, the same for each host built from one
tree (line ends made the same), and of the options that change it: two sides play only when it is the same.
A decompilation that still has the Dreamcast's lines is read as its own export (tools/export.py) writes it for the public, so
that a build from either has the same id.

  python -I net_id.py OUT.h LIST.txt [OPTION=VALUE ...]     LIST.txt: a line for each file, ROOT<TAB>FILE
"""
import hashlib, importlib.util, os, sys


def public_text(root, cuts={}):
    """what the tree at root does to its files' text before it goes out; nothing, where it is the public one"""
    tool = os.path.join(root, "tools", "export.py")
    if root not in cuts:
        cuts[root] = lambda text: text
        if os.path.exists(os.path.join(root, "doa2.sub")) and os.path.exists(tool):
            sys.dont_write_bytecode = True
            spec = importlib.util.spec_from_file_location("decomp_export", tool)
            module = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(module)
            cuts[root] = module.arcade_only
    return cuts[root]


def main(out, listing, *options):
    h, files = hashlib.sha256(), []
    with open(listing, encoding="utf-8") as f:
        for line in filter(None, f.read().split("\n")):
            root, path = line.split("\t")
            files.append((os.path.relpath(path, root).replace("\\", "/"), path, root))
    for name, path, root in sorted(set(files)):
        with open(path, "rb") as f:
            data = f.read().replace(b"\r\n", b"\n")
        data = public_text(root)(data.decode("latin-1")).encode("latin-1")
        h.update(name.encode() + b"\0" + len(data).to_bytes(8, "little") + data)
    for o in options:
        h.update(b"option\0" + o.encode() + b"\0")
    text = "#define DOA2_GAME_ID 0x%sull    /* %d files */\n" % (h.hexdigest()[:16], len(files))
    if not os.path.exists(out) or open(out).read() != text:
        with open(out, "w", newline="\n") as f:
            f.write(text)


main(*sys.argv[1:])
