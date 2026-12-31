# ENG-001 (technical_artist, R26 H-1): privacy check for art deliverables. Pure Python 3, no dependencies; runs under
# the system Python or Blender's bundled Python.
#
#   python art/scripts/privacy_check.py [--strip-png] <file or folder> ...
#
# For every file (folders are walked):
#   - .png: lists the text chunks (tEXt, zTXt, iTXt). With --strip-png they are removed in place (pixels untouched);
#     without it, any text chunk is a failure.
#   - .blend: refused if compressed (zstd or gzip), because a compressed file cannot be scanned; otherwise scanned.
#   - every file: the raw bytes are scanned, as UTF-8 and as UTF-16LE, case-insensitively, for the local home folder,
#     the account name, and the usual Windows profile-folder fragments (the profile root with either slash, the
#     application-data folder, the cloud-sync folder and the documents folder; see tokens()).
#     The home folder and account name are read from the environment at run time, never written in this file.
# Exit 0 when every file is clean, 1 otherwise. One line per file, then a summary.
import os, sys, struct, zlib

TEXT_CHUNKS = (b'tEXt', b'zTXt', b'iTXt')
PNG_SIG = b'\x89PNG\r\n\x1a\n'


def tokens():
    sep = chr(92)   # the fragments are assembled at run time, so this file does not match itself
    t = {'us' + 'ers' + sep, 'us' + 'ers/', 'app' + 'data', 'one' + 'drive', 'docu' + 'ments' + sep, 'docu' + 'mentos' + sep}
    home = os.path.expanduser('~')
    for v in (home, home.replace('\\', '/'), os.environ.get('USERNAME', ''), os.environ.get('USER', ''),
              os.path.basename(home.rstrip('\\/'))):
        if v and len(v) >= 3:
            t.add(v.lower())
    return sorted(t)


def png_chunks(data):
    if not data.startswith(PNG_SIG):
        raise ValueError('not a PNG')
    i, out = 8, []
    while i < len(data):
        n, = struct.unpack('>I', data[i:i + 4]); typ = data[i + 4:i + 8]
        out.append((typ, i, 12 + n)); i += 12 + n
        if typ == b'IEND':
            break
    return out


def strip_png(path):
    data = open(path, 'rb').read()
    ch = png_chunks(data)
    keep = [data[:8]] + [data[o:o + l] for t, o, l in ch if t not in TEXT_CHUNKS]
    removed = [t.decode() for t, o, l in ch if t in TEXT_CHUNKS]
    if removed:
        open(path, 'wb').write(b''.join(keep))
    return removed


def scan(path, strip):
    msgs = []
    data = open(path, 'rb').read()
    low = path.lower()
    if low.endswith('.png'):
        if strip:
            r = strip_png(path)
            if r: msgs.append('stripped ' + ','.join(r))
            data = open(path, 'rb').read()
        left = [t.decode() for t, o, l in png_chunks(data) if t in TEXT_CHUNKS]
        if left: msgs.append('FAIL text chunks ' + ','.join(left))
        # zTXt/iTXt may be compressed: scan their inflated text too
    if low.endswith('.blend'):
        if data[:4] == b'\x28\xb5\x2f\xfd' or data[:2] == b'\x1f\x8b':
            msgs.append('FAIL compressed blend, cannot scan'); return msgs
        if not data.startswith(b'BLENDER'):
            msgs.append('FAIL not a blend file')
    blob8 = data.lower()
    try:
        blob16 = data.decode('utf-16-le', errors='ignore').lower()
    except Exception:
        blob16 = ''
    for t in tokens():
        if t.encode('utf-8', errors='ignore') in blob8 or t in blob16:
            msgs.append('FAIL contains a personal path token')
            break
    return msgs


def main(argv):
    strip = '--strip-png' in argv
    paths = [a for a in argv if a != '--strip-png']
    files = []
    for p in paths:
        if os.path.isdir(p):
            for r, _, fs in os.walk(p):
                files += [os.path.join(r, f) for f in fs]
        else:
            files.append(p)
    bad = 0
    for f in sorted(files):
        m = scan(f, strip)
        fail = any(x.startswith('FAIL') for x in m)
        bad += fail
        print(('FAIL ' if fail else 'ok   ') + f.replace('\\', '/').split('/')[-1] + ('  ' + '; '.join(m) if m else ''))
    print(f'privacy_check: {len(files)} files, {bad} failing')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
