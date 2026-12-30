"""Read record metadata locally. Never export master payloads."""
from pathlib import Path
import struct
import zlib
import mmap

def records(path, types, groups=None):
    def each(pos, stop, ancestry):
        while pos < stop:
            kind, size, flags, key = struct.unpack_from('<4sIII', data, pos)
            if kind == b'GRUP':
                if size < 24 or pos + size > stop:
                    raise ValueError('Invalid group length')
                if ancestry or not groups or data[pos+8:pos+12] in groups:
                    yield from each(pos+24, pos+size, ancestry+[(key,flags)])
                pos += size
                continue
            end = pos + 24 + size
            if end > stop:
                raise ValueError('Invalid record length')
            if kind in types and not flags & 0x20:
                raw = data[pos+24:end]
                if flags & 0x40000:
                    raw = zlib.decompress(raw[4:])
                fields, i, wide = {}, 0, None
                while i < len(raw):
                    name, n = struct.unpack_from('<4sH', raw, i)
                    i += 6
                    if name == b'XXXX':
                        wide, = struct.unpack_from('<I',raw,i)
                        i += 4
                        continue
                    if wide is not None:
                        n, wide = wide, None
                    if i+n > len(raw):
                        raise ValueError('Invalid field length')
                    fields.setdefault(name,[]).append(raw[i:i+n])
                    i += n
                yield kind,key,flags,fields,ancestry
            pos = end
    with open(path, 'rb') as stream, mmap.mmap(stream.fileno(),0,access=mmap.ACCESS_READ) as data:
        yield from each(0,len(data),[])

def first(fields,key,default=b''):
    return fields.get(key,[default])[0]

def editor(fields):
    return first(fields,b'EDID').rstrip(b'\0').decode('ascii',errors='replace')

if __name__ == '__main__':
    import argparse,re
    parser=argparse.ArgumentParser()
    parser.add_argument('master',type=Path)
    parser.add_argument('pattern')
    parser.add_argument('--types',default='STAT,FURN,MISC,ALCH,INGR,NPC_,ACTI,CONT,FLOR,DOOR,IDLE,WRLD,CELL,PACK,LTEX')
    args=parser.parse_args()
    wanted={s.encode() for s in args.types.split(',')}
    for kind,key,flags,fields,groups in records(args.master,wanted,wanted|{b'WRLD'}):
        ed=editor(fields)
        if re.search(args.pattern,ed,re.I):
            bounds=first(fields,b'OBND')
            print(kind.decode(), f'{key:08X}',ed,struct.unpack('<6h',bounds) if len(bounds)==12 else '')
