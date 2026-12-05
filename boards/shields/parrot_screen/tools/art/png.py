import zlib, struct
def write_png(path, rows):  # rows: list of lists of 0/1 (1=white)
    h=len(rows); w=len(rows[0])
    raw=b''.join(b'\x00'+bytes(255 if v else 0 for v in r) for r in rows)
    def chunk(t,d): return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    open(path,'wb').write(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,0,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
def scale(rows,k): return [ [v for v in r for _ in range(k)] for r in rows for _ in range(k)]
