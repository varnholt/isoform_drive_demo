# does the lap join up? compares the end of a lap with its start and with ordinary neighbours
import numpy as np
n=1280*720*3;a=np.fromfile('s0.raw','u1').reshape(-1,n).astype(int);b=np.fromfile('s1.raw','u1').reshape(-1,n).astype(int)
d=lambda x,y:round(float(abs(x-y).mean()),2)
print('same moment, one lap apart:',d(a[0],b[6]),d(a[3],b[9]))
print('neighbouring pictures:',[d(b[i],b[i+1]) for i in range(len(b)-1)],'(the join is number 6)')
print('last picture of the clip to its first:',d(b[5],a[0]))
