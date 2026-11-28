"""Rebuild or audit the pinned Strix OS 1.0.7.15 CROWN2 OTA offline."""

import argparse
import hashlib
import json
from pathlib import Path
import stat
import subprocess
import zipfile

HERE = Path(__file__).resolve().parent
AP = 'nuttx_ap.bin'
MANIFEST = 'OtaFileInfo.json'
FLASH = 0x10190000
AP_LIMIT = 9_600_000
STARTUP_RECORDS = (0x408, 0x414, 0x574, 0x580, 0x58c, 0x5a0, 0x674)
FLAGS = (
    '--target=arm-none-eabi', '-mcpu=cortex-m33', '-mthumb', '-mfloat-abi=hard',
    '-mfpu=fpv5-sp-d16', '-ffreestanding', '-fno-builtin', '-Os', '-Wall',
    '-Wextra', '-Werror', '-DTIO_IMAGE_RX_WIDE=1', '-DTIO_DISPLAY_RUNTIME=1',
    '-DTDP_FREESTANDING', '-DTIO_ANIMATION_EXPERIMENT=1', '-DTIO_MUSIC_RUNTIME=1',
    '-DTD_DIAGNOSTICS_RUNTIME=1', '-DTD_FREESTANDING=1', '-DTD_STOCK_10412=0',
    '-DTD_STOCK_1055=1', '-ffunction-sections', '-fdata-sections',
)


def digest(data, algorithm='sha256'):
    return hashlib.new(algorithm, data).hexdigest()


def read_archive(path, expected):
    assert path.stat().st_size < 32_000_000
    assert digest(path.read_bytes()) == expected, f'Unexpected SHA-256 for {path.name}'
    with zipfile.ZipFile(path) as archive:
        entries = archive.infolist()
        names = {item.filename for item in entries}
        assert len(entries) == len(names) == 20
        assert sum(item.file_size for item in entries) < 32_000_000
        assert all(not item.is_dir() and not stat.S_ISLNK(item.external_attr >> 16)
                   and Path(item.filename).name == item.filename and not item.filename.startswith('.')
                   for item in entries)
        payloads = {item.filename: archive.read(item) for item in entries}
    rows = json.loads(payloads[MANIFEST])
    assert len(rows) == 19 and {row['Name'] for row in rows} == names - {MANIFEST}
    for row in rows:
        data = payloads[row['Name']]
        assert len(data) == row['Size'] and digest(data, 'md5') == row['Md5']
    return payloads, rows


def apply_extension(stock, module, spec):
    at = int(spec['moduleVA'], 16) - FLASH
    assert at == (len(stock) - 8 + 63) & ~63
    assert digest(stock) == spec['stockAPSHA256']
    assert len(module) == spec['moduleBytes'] and digest(module) == spec['moduleSHA256']
    ap = bytearray(stock[:-8])
    occupied = set()
    assert len(spec['edits']) == 27
    for edit in spec['edits']:
        start = int(edit['offset'], 16)
        before = bytes.fromhex(edit['before'])
        after = bytes.fromhex(edit['after'])
        positions = set(range(start, start + len(before)))
        assert start >= 16 and start % 2 == 0 and len(before) == len(after)
        assert before != after and not occupied.intersection(positions)
        assert start + len(before) <= len(ap)
        assert ap[start:start + len(before)] == before, edit['name']
        ap[start:start + len(after)] = after
        occupied.update(positions)
    ap += bytes(at - len(ap)) + module
    ap += bytes(-len(ap) % 4) + stock[-8:]
    assert all(ap[start:start + 12] == stock[start:start + 12] for start in STARTUP_RECORDS)
    assert len(ap) == spec['apBytes'] <= AP_LIMIT
    assert digest(ap) == spec['apSHA256']
    return bytes(ap)


def audit(stock_path, candidate_path, spec):
    stock, original_rows = read_archive(stock_path, spec['stockSHA256'])
    candidate, rows = read_archive(candidate_path, spec['archiveSHA256'])
    at = int(spec['moduleVA'], 16) - FLASH
    ap = candidate[AP]
    module = ap[at:at + spec['moduleBytes']]
    assert ap == apply_extension(stock[AP], module, spec)
    assert [row['Name'] for row in rows] == [row['Name'] for row in original_rows]
    for original, current in zip(original_rows, rows):
        name = original['Name']
        if name == AP:
            assert current == {**original, 'Size': len(ap), 'Md5': digest(ap, 'md5')}
        else:
            assert current == original and candidate[name] == stock[name], name
    return {
        'passed': True, 'baseline': spec['baseline'], 'archiveEntries': len(candidate),
        'unchangedPayloads': len(rows) - 1, 'apBytes': len(ap), 'apLimit': AP_LIMIT,
        'apSHA256': digest(ap), 'moduleSHA256': digest(module),
        'archiveSHA256': spec['archiveSHA256'], 'checkedEdits': len(spec['edits']),
        'startupRecordsPreserved': len(STARTUP_RECORDS), 'deviceIO': False,
    }


def compile_module(llvm, out, sources):
    src = HERE / 'src'
    flags = (*FLAGS, '-I', src, '-I', src / 'app-runtime-v1/arm-include',
             '-I', HERE / 'include', '-include', src / 'firmware_profile.h')
    frames = HERE / 'assets/animation-frames.l8'
    assert digest(frames.read_bytes()) == 'f758dd6e3cdf5fc6550238df26e46111e9d45d098b9d95f649626ea58210ee1d'
    animation = out / 'animation.S'
    animation.write_text(
        '.section .rodata.ta_asset,"a",%progbits\n.balign 64\n.global ta_asset\n'
        '.type ta_asset,%object\nta_asset:\n'
        f'.incbin "{frames}", 0, 33792\n.size ta_asset, .-ta_asset\n'
    )
    objects = []
    for index, row in enumerate(sources):
        file = animation if row['path'] == '@generated-animation' else HERE / row['path']
        if row['sha256']:
            assert digest(file.read_bytes()) == row['sha256'], f'Edited source: {row["path"]}'
        obj = out / f'{index:02d}-{file.stem}.o'
        subprocess.run([llvm / 'clang', *flags, '-c', file, '-o', obj], check=True)
        objects.append(obj)

    elf = out / 'module.elf'
    subprocess.run([llvm / 'ld.lld', '--fatal-warnings', '--no-undefined',
                    '-e', 'm8_hook_ctor', '-T', HERE / 'link.ld', *objects,
                    '-o', elf], check=True)
    assert not subprocess.check_output([llvm / 'llvm-nm', '-u', elf]).strip()
    module = out / 'module.bin'
    subprocess.run([llvm / 'llvm-objcopy', '-O', 'binary', elf, module], check=True)
    return module.read_bytes()


def build(stock_path, llvm, out, spec):
    stock, rows = read_archive(stock_path, spec['stockSHA256'])
    out.mkdir(parents=True, exist_ok=False)
    ap = apply_extension(stock[AP], compile_module(llvm, out, spec['sources']), spec)
    for row in rows:
        if row['Name'] == AP:
            row.update(Size=len(ap), Md5=digest(ap, 'md5'))
    stock[AP] = ap
    stock[MANIFEST] = (json.dumps(rows, indent=2) + '\n').encode()
    candidate_path = out / spec['archiveName']
    with zipfile.ZipFile(candidate_path, 'x', zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name, data in stock.items():
            info = zipfile.ZipInfo(name, (2026, 11, 28, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(info, data, compresslevel=9)
    return audit(stock_path, candidate_path, spec)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stock', type=Path, required=True)
    parser.add_argument('--audit', type=Path, help='check an existing OTA ZIP')
    parser.add_argument('--llvm-bin', type=Path)
    parser.add_argument('--out', type=Path)
    args = parser.parse_args()
    if not __debug__:
        parser.error('run Python without optimization so integrity checks remain active')
    spec = json.loads((HERE / 'build-inputs.json').read_text())
    if args.audit:
        result = audit(args.stock, args.audit, spec)
    else:
        if args.llvm_bin is None or args.out is None:
            parser.error('--llvm-bin and --out are required for rebuilding')
        result = build(args.stock, args.llvm_bin, args.out, spec)
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
