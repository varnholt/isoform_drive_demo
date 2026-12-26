# trace.py FILE: how evenly did the pictures come? (written with TRACE=FILE autobahn.exe)
import sys,numpy as np
a=np.loadtxt(sys.argv[1]);t,dt,step,off,cpu,sc=a.T
print('first pictures: time ms / step ms / sound ahead ms / scale');[print('  t=%.2f %6.1f %6.1f %7.1f  %.2f'%(t[i],dt[i],step[i],off[i],sc[i])) for i in range(8)]
for lo in range(0,12,1):
    m=(t>=lo)&(t<lo+1)
    if m.any():print('second %2d: %3d pictures, late (>20 ms) %2d, longest %5.1f ms, steps %4.1f..%4.1f ms, sound off %6.1f..%5.1f ms, scale %.2f..%.2f'%(lo,m.sum(),(dt[m]>20).sum(),dt[m].max(),step[m].min(),step[m].max(),off[m].min(),off[m].max(),sc[m].min(),sc[m].max()))
