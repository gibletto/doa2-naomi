"""A folder as a .zip that comes out the same each time: its files in the order of their names, all with one time.

  python -I tools/zip.py FOLDER OUT.zip SECONDS     SECONDS: since 1970, in UTC; the zip has FOLDER's own name at its top
"""
import os, sys, time, zipfile

folder, out, when = sys.argv[1].rstrip("/\\"), sys.argv[2], max(int(sys.argv[3]), 315532800)     # a zip begins in 1980
top, names = os.path.basename(folder), []
for at, folders, files in os.walk(folder):
    rel = os.path.relpath(at, folder).replace("\\", "/")
    base = top + "/" if rel == "." else "%s/%s/" % (top, rel)
    names += [(base, None)] + [(base + f, os.path.join(at, f)) for f in files]
with zipfile.ZipFile(out, "w") as z:
    for name, path in sorted(names):
        info = zipfile.ZipInfo(name, time.gmtime(when)[:6])
        info.create_system = 3
        info.external_attr = (0o40755 << 16 | 0x10) if path is None else 0o100644 << 16
        data = b"" if path is None else open(path, "rb").read()
        z.writestr(info, data, zipfile.ZIP_STORED if path is None else zipfile.ZIP_DEFLATED, None if path is None else 9)
