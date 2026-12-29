#!/usr/bin/env python3
"""tools/follow.py on every level and mode in the emulator: every difference is a false alarm or an error in the notes. About 12 minutes.

  python tools/follow_all.py [some]     a fixed lawn in the levels, nothing planted in the modes
  python tools/follow_all.py plants     any plant anywhere the original allows, all the time
  further words: 5000 = so many updates each (14,000 otherwise); seed3 = other plants; 2/3 = the second of three equal parts, to run side by side
"""
import sys; from concurrent.futures import ProcessPoolExecutor, as_completed
from follow import emulated
lawn=[(c,r,k) for r in range(5) for c,k in ((0,1),(1,0),(2,5),(4,3))]
SEED=next((int(a[4:]) for a in sys.argv[1:] if a[:4]=="seed"),0)
UPDATES=next((int(a) for a in sys.argv[1:] if a.isdigit()),14000); PART,OF=next((map(int,a.split("/")) for a in sys.argv[1:] if "/" in a),(1,1))
def run(l):
    wet = isinstance(l,int) and 20<l<=40; plants = [p for p in lawn if not(wet and p[1] in(2,3))] if isinstance(l,int) and l<=40 else []
    if "plants" in sys.argv: plants = (l if isinstance(l,int) else 100+l[1])+1000*SEED
    try: return emulated((l,plants,"",UPDATES))
    except Exception as e: return ((l,),-1,0,type(e).__name__+" "+str(e)[:200])
if __name__=="__main__":
    todo=[1,2,4,7,8,11,10,14,28,31,38,37,("mode",23),("mode",28)] if "some" in sys.argv else list(range(1,51))+[("mode",i) for i in range(1,73)]; good=0; todo=todo[PART-1::OF]
    with ProcessPoolExecutor(4) as pool:
        for f in as_completed([pool.submit(run,l) for l in todo]):
            job,wrong,n,text=f.result(); good+=wrong==0
            if wrong==0: print("ok",job[0],n,flush=True); continue
            print("==",job[0],n,wrong,text if wrong<0 else "",flush=True)
            for l in text.splitlines():
                if l.startswith(("DIFF","     ")) or "DIFFERENT" in l: print("   ",l[:170],flush=True)
    print("without difference",good,"of",len(todo))
