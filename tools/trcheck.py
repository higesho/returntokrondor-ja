# 全部の原文を画面と同じ形（使用者付き・行末カンマなし・行ごと改行）にして trtest に通し、未訳と混ざりを出す
import os,csv,re,subprocess,glob,sys
sys.stdout.reconfigure(encoding='utf-8')
L=[]
def add(k,t): L.append((k,t))
US=['Warrior','Thief','Mage','Priest','Warrior, Thief, Mage','Warrior, Thief, Priest, Mage','Warrior, Priest']
for f in glob.glob('work/src/*.tsv'):
    n=f.replace('\\','/').split('/')[-1][:-4]
    if n in('ktxraw',): continue
    for l in open(f,encoding='utf-8'):
        a=l.rstrip('\n').split('\t')
        if len(a)<3 or not a[2].strip(): continue
        t=a[2]; add(n+':'+a[1],t)
        nc=re.sub(r',(\\n|$)',r'\1',t)
        if nc!=t: add(n+':'+a[1]+'(,なし)',nc)
        if a[0]=='desc':
            i=len(L)%len(US); add(n+':'+a[1]+'(使用者)','Users : '+US[i]+'\\n\\n'+nc); add(n+':'+a[1]+'(使用者1行)','Users : '+US[i]+'\\n\\n'+nc.replace('\\n',' '))
open('work/trin.txt','w',encoding='cp1252',errors='replace',newline='\n').write('\n'.join(t for _,t in L)+'\n')
subprocess.run([os.path.abspath('build/trt/trtest.exe'),'build/RtK_JP/','work/trin.txt','work/trout.txt'],check=True)
o=open('work/trout.txt',encoding='utf-8').read().split('\n')[:-1]
assert len(o)==len(L),(len(o),len(L))
bad=[(k,t,r) for (k,t),r in zip(L,o) if r.split('\t')[0] in('NOTR','MIX')]
print('検査',len(L),'未訳/混ざり',len(bad))
for k,t,r in bad: print(r.split('\t')[0],k,'|',t[:110],'|',r.split('\t')[1][:60])
