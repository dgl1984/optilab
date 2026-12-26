#!/usr/bin/env python3
"""Deterministic Core delivery peak audit (not certified compliance)."""
import argparse, csv, json, math, struct, subprocess, tempfile
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import numpy as np

def write(path,a,fs):
 data=np.asarray(a,dtype='<f4').tobytes();fmt=struct.pack('<HHIIHH',3,2,fs,fs*8,8,32)
 path.write_bytes(b'RIFF'+struct.pack('<I',36+len(data))+b'WAVEfmt '+struct.pack('<I',16)+fmt+b'data'+struct.pack('<I',len(data))+data)
def read(path):
 b=path.read_bytes();pos=12
 while pos+8<=len(b):
  tag=b[pos:pos+4];n=struct.unpack_from('<I',b,pos+4)[0];pos+=8
  if tag==b'data':return np.frombuffer(b[pos:pos+n],dtype='<f4').reshape(-1,2).astype(float)
  pos+=n+(n%2)
 raise RuntimeError('No data')
def reconstructed(a,taps=128):
 if a.ndim!=2 or a.shape[0]==0 or a.shape[1]!=2 or not np.isfinite(a).all():
  raise ValueError("Invalid or non-finite stereo audio in adversarial test")
 peak=float(np.max(np.abs(a)));k=np.arange(taps)-(taps//2-1);window=np.blackman(taps)
 for phase in range(1,32):
  h=np.sinc(k-phase/32)*window;h/=h.sum()
  for ch in range(2):
   y=np.convolve(a[:,ch],h,mode='full')
   if not np.isfinite(y).all():raise ValueError("Non-finite reconstructed audio in adversarial test")
   peak=max(peak,float(np.max(np.abs(y))))
 return 20*math.log10(max(peak,1e-15))
def main():
 p=argparse.ArgumentParser();p.add_argument('--audit',type=Path,required=True);p.add_argument('--report',type=Path,required=True);p.add_argument('--workers',type=int,default=4);args=p.parse_args();exe=args.audit.resolve()
 with tempfile.TemporaryDirectory(prefix='optilab-delivery-') as tmp:
  root=Path(tmp);jobs=[]
  for fs in (8000,44100,48000,96000,192000,768000):
   t=np.arange(int(fs*.25))/fs;n=len(t);active=(t>.02)&(t<.20)
   cases=('impulse','alternating','sine997','near_nyquist','square','multitone','antiphase') if fs not in (8000,768000) else ('impulse','alternating','near_nyquist')
   for name in cases:
    if name=='impulse':x=np.zeros(n);x[int(fs*.03)]=8
    elif name=='alternating':x=4*((np.arange(n)%2)*2-1)*active
    elif name=='sine997':x=4*np.sin(2*np.pi*997*t)*active
    elif name=='near_nyquist':x=4*np.sin(2*np.pi*.47*fs*t+.7)*active
    elif name=='square':x=4*np.sign(np.sin(2*np.pi*101*t))*active
    elif name=='multitone':x=2*(np.sin(2*np.pi*317*t)+np.sin(2*np.pi*6007*t))*active
    else:x=4*np.sin(2*np.pi*200*t)*active
    src=root/f'{name}-{fs}.wav';write(src,np.column_stack([x,-x if name=='antiphase' else .7*x]),fs)
    for m in range(3):
     for adapt in (84,100):jobs.append((src,m,adapt))
  def run(job):
   src,m,a=job;dst=root/f'{src.stem}-m{m}-a{a}.wav';rep=dst.with_suffix('.csv');subprocess.run([str(exe),str(src),str(dst),str(m),str(a),str(rep)],check=True);row=next(csv.DictReader(rep.open()));row['case']=src.stem;row['tp32_db']=reconstructed(read(dst));dst.unlink();rep.unlink();return row
  with ThreadPoolExecutor(max_workers=args.workers) as pool:
   rows=[]
   for row in pool.map(run,jobs):
    rows.append(row)
    if len(rows)%24==0:print(f'{len(rows)}/{len(jobs)} complete',flush=True)
  args.report.write_text(json.dumps(rows,indent=2));bad=[x for x in rows if x['tp32_db']>0];print('above zero:',len(bad),'of',len(rows),'worst:',max(x['tp32_db'] for x in rows),flush=True)
  return bool(bad)
if __name__=='__main__':raise SystemExit(main())
