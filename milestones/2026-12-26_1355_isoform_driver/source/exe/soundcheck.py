# the program's own synth against Sointu's reference player
import numpy as np,wave
n=np.fromfile('n.raw','<f4').reshape(-1,2);w=wave.open('../music/song.wav');g=np.frombuffer(w.readframes(9**9),'<i2').reshape(-1,2)/32768.
print(n.shape,g.shape,'peak',abs(n).max(),'nan',np.isnan(n).sum())
k=min(len(n),len(g));e=n[:k]-g[:k];r=lambda x:20*np.log10(np.sqrt((x**2).mean())+1e-9);print('program: signal %.1f dB, reference %.1f dB, difference %.1f dB'%(r(n),r(g),r(e)))
