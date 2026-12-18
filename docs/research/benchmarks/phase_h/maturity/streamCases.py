from pathlib import Path
import sys
out=Path(sys.argv[1])
out.mkdir(exist_ok=False)
for size in (10,32,64,128):
    path=out/f'input{size}.csv'
    header=b'ID,Label,Value\r\n'
    base,extra=divmod((size<<20)-len(header),100000)
    with path.open('xb') as f:
        f.write(header)
        for i in range(100000):
            begin=f'{i:08},x{i:06}'.encode()
            end=f',{9007199254740993+i}\r\n'.encode()
            f.write(begin+b'a'*(base+(i<extra)-len(begin)-len(end))+end)
    assert path.stat().st_size==size<<20
