#!/usr/bin/env python3
"""Generate a 19-second stereo test loop for listening to the plugins.

    python3 Testing/make-test-loop.py out.wav

It's 8 bars at 100 bpm, 44.1 kHz, 16-bit: a saw bass and kick for the low end,
wide pad chords, a bright plucked melody, and snare and hi-hats for transients.
Standard library only, and the noise is seeded, so every run writes the same file
and before/after renders stay comparable.
"""
import math, random, struct, wave, sys
sr=44100; bpm=100; beat=60/bpm; bars=8; n=int(sr*beat*4*bars)
L=[0.0]*n; R=[0.0]*n; random.seed(1)
def add(t0,dur,fn,gain,pan=0.5):
    a=int(t0*sr); m=min(int(dur*sr),n-a)
    for k in range(m):
        v=fn(k/sr,dur)*gain; L[a+k]+=v*(1-pan)*2*0.5; R[a+k]+=v*pan*2*0.5
def env(t,d,att=0.005,rel=0.08): return min(1,t/att)*min(1,max(0,(d-t)/rel))
mtof=lambda m:440*2**((m-69)/12)
# bass: saw-ish, low end
bassline=[36,36,43,41, 36,36,39,41]
for b in range(bars):
    for q in range(4):
        f=mtof(bassline[(b*4+q)%8]); 
        add((b*4+q)*beat, beat*0.9, lambda t,d,f=f: env(t,d)*sum(math.sin(2*math.pi*f*h*t)/h for h in range(1,9)), 0.35)
# pad chords: harmonic-rich, wide
chords=[[60,63,67,70],[58,62,65,69],[56,60,63,67],[55,58,62,65]]
for b in range(bars):
    for i,m in enumerate(chords[b%4]):
        f=mtof(m); det=1+0.003*(i-1.5)
        add(b*4*beat, 4*beat, lambda t,d,f=f*det: env(t,d,0.4,0.6)*sum(math.sin(2*math.pi*f*h*t)/(h*h) for h in range(1,6)), 0.08, 0.2+0.2*i)
# melody: bright pluck
mel=[72,75,77,79,77,75,74,70]
for b in range(bars):
    for e in range(8):
        if (b+e)%3==2: continue
        f=mtof(mel[(e+b)%8]+ (12 if b>=4 and e%4==0 else 0))
        add((b*4+e*0.5)*beat, beat*0.45, lambda t,d,f=f: math.exp(-6*t)*env(t,d)*(math.sin(2*math.pi*f*t)+0.4*math.sin(2*math.pi*2*f*t)), 0.18, 0.65)
# drums
for b in range(bars):
    for q in range(4):
        t0=(b*4+q)*beat
        add(t0,0.35,lambda t,d: math.exp(-9*t)*math.sin(2*math.pi*(50+90*math.exp(-30*t))*t),0.7)  # kick
        if q in (1,3): add(t0,0.2,lambda t,d: math.exp(-18*t)*(random.uniform(-1,1)*0.8+0.3*math.sin(2*math.pi*190*t)),0.35)  # snare
        for h in (0,0.5): add(t0+h*beat,0.05,lambda t,d: math.exp(-80*t)*random.uniform(-1,1),0.12,0.35)  # hats
peak=max(max(abs(x) for x in L),max(abs(x) for x in R)); g=0.89/peak
if len(sys.argv) != 2: sys.exit("usage: make-test-loop.py out.wav")
w=wave.open(sys.argv[1],'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(sr)
w.writeframes(b''.join(struct.pack('<hh',int(l*g*32767),int(r*g*32767)) for l,r in zip(L,R))); w.close()
print(f"{n/sr:.1f}s written")
