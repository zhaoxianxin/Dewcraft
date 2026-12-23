"""Procedural bells and bubbles, no external recordings."""
import math, wave, struct
from pathlib import Path
root = Path(__file__).resolve().parents[1]/'Resources'
def synth(name, duration, score):
    rate=44100
    def sample(t):
        out=0
        for start,hz,bend,decay,vol in score:
            u=t-start
            if u<0: continue
            phase=math.tau*(hz*u+bend*(u+.019*math.exp(-u/.019)-.019))
            out+=vol*min(1,u*180)*math.exp(-u/decay)*(math.sin(phase)+.26*math.sin(2.003*phase)+.085*math.sin(3.005*phase))
        return int(22000*min(1,(duration-t)*45)*max(-1,min(1,out)))
    with wave.open(str(root/(name+'.wav')),'wb') as audio:
        audio.setparams((1,2,rate,0,'NONE','NONE'))
        audio.writeframes(b''.join(struct.pack('<h',sample(i/rate)) for i in range(int(rate*duration))))
synth('click',.16,[(0,760,-270,.029,.54),(.015,1410,-200,.024,.23)])
synth('bounce',.22,[(0,290,390,.045,.55),(0,870,-270,.044,.1)])
synth('collect',.32,[(0,540,460,.057,.48),(.05,1500,90,.067,.16)])
synth('win',1.9,[(j*.123,f,0,.39,.43) for j,f in enumerate([392,493.88,587.33,783.99,987.77,1174.66])])

