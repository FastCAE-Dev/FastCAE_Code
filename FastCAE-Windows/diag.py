import re,sys,pathlib,collections
for a in sys.argv[1:]:
 p=pathlib.Path('FastCAE-Windows')/(a+'.build.log')
 if not p.exists():continue
 t=p.read_bytes().decode('utf8','replace')
 print(a,re.findall(r'^\[\d+/\d+\].{1,100}',t,re.M)[-1:])
 errors=[x.replace('D:\\FastCAECodeBase-master\\FastCAE-Windows\\'+a+'\\','')[:200] for x in t.splitlines() if re.search(r'error C\d+|error LNK|ninja: error|: fatal error|^Auto\w+ error|^LINK :|^RC :| : error ',x,re.I)]
 print(len(errors))
 for x,count in collections.Counter(errors).most_common(14):print(count,x)

