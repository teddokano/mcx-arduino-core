"""80 echoes of 32 KB through usb_echo.ino: python3 block_test.py <J8 port>"""
import os,select,sys,tty,time,random
fd=os.open(sys.argv[1],os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK); tty.setraw(fd); time.sleep(.3)
for mode in (b'e',b'b')*4:
    bad=0;short=0
    for k in range(10):
        data=bytes(65+((i*7+i//64)%50) for i in range(32768))
        os.write(fd,mode); s=0; got=b''; t=time.time()
        while len(got)<len(data) and time.time()-t<3:
            r,w,_=select.select([fd],[fd] if s<len(data) else [],[],.1)
            if r: got+=os.read(fd,65536)
            if w:
                try: s+=os.write(fd,data[s:s+4096])
                except BlockingIOError: pass
        os.write(fd,b'~'); time.sleep(.05)
        if select.select([fd],[],[],.1)[0]: got+=os.read(fd,65536)
        g=got.rstrip(b'~')
        if g!=data:
            j=next((i for i,(a,b) in enumerate(zip(g,data)) if a!=b),min(len(g),len(data)))
            bad+=1; print(mode,'len',len(g),'sent',s,'first diff',j,j%64,j%256,g[max(0,j-8):j+16],data[max(0,j-8):j+16], 'skip', data.find(g[j:j+24])-j)
    print(mode,'bad',bad,'of 10')
