"""Original test tones, no external assets. Run from MAG_ENGINE."""
from pathlib import Path
import wave, struct, math
folder=Path("data/audio");folder.mkdir(exist_ok=True)
for name,seconds,hz in [("step",.09,100),("swish",.22,680),("impact",.16,65),("room",4,110)]:
    count=int(48000*seconds);pcm=bytearray()
    for i in range(count):
        t=i/48000; envelope=min(1,i/240)*(1-i/count)**2 if name!="room" else .22
        signal=math.sin(2*math.pi*hz*t)
        if name=="swish":signal=math.sin(2*math.pi*(hz*t+1100*t*t))
        pcm+=struct.pack("<h",int(signal*envelope*9000))
    with wave.open(str(folder/(name+".wav")),"wb") as w:
        w.setnchannels(1);w.setsampwidth(2);w.setframerate(48000);w.writeframes(pcm)
