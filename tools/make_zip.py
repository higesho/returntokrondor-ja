"""リリース用 zip を作る：release/ReturnToKrondor_JP.zip
日本語のファイル名は cp932 のまま入れ、UTF-8 フラグは立てない。区切りは / にする。"""
import os, sys, zipfile, hashlib
J = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = J + '/release/ReturnToKrondor_JP.zip'
DATE = (2026, 12, 23, 12, 0, 0)
sys.stdout.reconfigure(encoding='utf-8')


class CpInfo(zipfile.ZipInfo):
    def _encodeFilenameFlags(self):
        return self.filename.encode('cp932'), self.flag_bits & ~0x800


def crlf_bom(p):
    t = open(p, encoding='utf-8-sig').read().replace('\r\n', '\n').replace('\n', '\r\n')
    return b'\xef\xbb\xbf' + t.encode('utf-8')


rd = lambda p: open(J + '/' + p, 'rb').read()
dll = rd('build/dsound.dll')
for bad in (b'cmd.txt', b'rkjp.log', b'drawn.txt', b'RKJP-TEST', b'RKJP_SKIM', b'capture', b'SwitchToThisWindow'):
    if bad in dll: sys.exit(f'テスト版の DLL ではないか: {bad}')
files = [(dll, 'dsound.dll'), (crlf_bom(J + '/release/読んでください.txt'), '読んでください.txt'),
         (rd('release/OFL.txt'), 'OFL.txt'), (rd('src/minhook/LICENSE.txt'), 'MinHook_LICENSE.txt')]
B = J + '/build/RtK_JP'
for d, _, fs in sorted(os.walk(B)):
    for f in sorted(fs):
        p = os.path.join(d, f); r = os.path.relpath(p, J + '/build').replace(os.sep, '/')
        if not f.endswith(('.txt', '.tsv', '.bin', '.ttf')): sys.exit('想定外のファイル ' + r)
        files.append((open(p, 'rb').read(), r))
if os.path.exists(OUT): os.remove(OUT)
with zipfile.ZipFile(OUT, 'w') as z:
    for data, name in files:
        i = CpInfo(name, date_time=DATE); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, data, compresslevel=9)
print(len(files), os.path.getsize(OUT), hashlib.sha256(open(OUT, 'rb').read()).hexdigest())
print([n for n in zipfile.ZipFile(OUT).namelist() if chr(92) in n])
