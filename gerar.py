"""Gera um aviso de cada vez. Nunca lê o arquivo da agenda."""
import sys,os,asyncio,math,wave,array,tempfile
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here/'lib'))

async def make(name, target, marker):
    import edge_tts, miniaudio
    req=edge_tts.Communicate(name+'!', 'pt-BR-ThalitaMultilingualNeural',
                             rate='-9%',pitch='-4Hz', connect_timeout=8, receive_timeout=15)
    audio=bytearray()
    async for chunk in req.stream():
        if chunk["type"]=="audio":
            audio.extend(chunk["data"])
            if len(audio)>250000: raise ValueError()
    pcm=miniaudio.decode(bytes(audio),nchannels=1,sample_rate=22050).samples
    if not 4400<len(pcm)<880000: raise ValueError()
    a=next(i for i,v in enumerate(pcm) if abs(v)>105)
    b=len(pcm)-next(i for i,v in enumerate(reversed(pcm)) if abs(v)>105)
    pcm=pcm[max(0,a-1050):b+1600]
    if b-a<1800: raise ValueError()
    gain=min(27600/max(map(abs,pcm)),4150/math.sqrt(sum(v*v for v in pcm)/len(pcm)))
    data=array.array('h',[0])*1400
    data.extend(int(v*gain*min(1,i/240,(len(pcm)-1-i)/360)) for i,v in enumerate(pcm))
    data.extend([0]*2500)
    fd,path=tempfile.mkstemp(dir=target.parent,suffix='.tmp')
    try:
        with os.fdopen(fd,'wb') as stream,wave.open(stream,'wb') as w:
            w.setparams((1,2,22050,0,'NONE','not compressed'))
            w.writeframes(data.tobytes())
        if not marker.exists():os.replace(path,target)
    finally: Path(path).unlink(missing_ok=True)

async def main():
    raw=bytes.fromhex(sys.argv[1])
    name=raw.decode('utf-16le')
    if not name.strip() or len(raw)>254: return 2
    key=14695981039346656037
    for v in raw:key=((key^v)*1099511628211)&((1<<64)-1)
    folder=Path(sys.argv[3])/'Vozes'
    folder.mkdir(exist_ok=True)
    target=folder/f'{key:016X}.wav'
    marker=folder/f'{int(sys.argv[2],16):016X}.local'
    if marker.exists():return 0
    if target.exists() and target.stat().st_size>44:return 0
    await asyncio.wait_for(make(name,target,marker),35)
    return 0
if __name__=='__main__':
    try:sys.exit(asyncio.run(main()))
    except Exception:sys.exit(3)

