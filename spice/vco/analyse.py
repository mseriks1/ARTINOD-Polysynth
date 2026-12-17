import numpy as np, sys
d=np.loadtxt(sys.argv[1] if len(sys.argv)>1 else 'vco1_out.txt',usecols=(0,1,2))
t,s,c=d.T
m=t>t[-1]*0.4; t,s,c=t[m],s[m],c[m]
print('saw min/max %.3f %.3f'%(s.min(),s.max()))
i=np.where((s[:-1]>5)&(s[1:]<=5))[0]
if len(i)<3: print('no clean resets'); sys.exit()
tc=t[i]+(5-s[i])/(s[i+1]-s[i])*(t[i+1]-t[i]); per=np.diff(tc)
print('f = %.4f Hz (%d periods)'%(1/per.mean(),len(per)))
# reset duration: time saw spends falling (from peak to minimum)
k=i[1]; w=(t>tc[1]-3e-6)&(t<tc[1]+3e-6)
tt,ss,cc=t[w],s[w],c[w]
pk=np.argmax(ss); mn=np.argmin(ss)
print('peak %.3f V, trough %.3f V, fall time %.3f us, comparator high %.3f us'%(ss[pk],ss[mn],(tt[mn]-tt[pk])*1e6,(np.sum(np.diff(tt)*(cc[:-1]>0)))*1e6))
