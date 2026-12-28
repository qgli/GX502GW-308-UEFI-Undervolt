"""Index IFR against original 1-based source lines. No evaluation of conditions."""
from pathlib import Path
import csv,json,re
here=Path(__file__).resolve().parent
versions=('308',)

def parse(v):
    lines=(here/f'Setup-{v}-IFR.txt').read_bytes().decode('utf8').split('\n')
    rows=[]
    form=title=''
    for j,line in enumerate(lines):
        m=re.match(r'\s*Form FormId: (\w+), Title: "(.*)"',line)
        if m: form,title=m.groups()
        elif 'QuestionId: ' not in line: continue
        def get(k):
            x=re.search(r'\b'+k+r': ([\w]+)',line)
            return x[1] if x else ''
        prompt=re.search('Prompt: "(.*?)", Help:',line)
        depth=len(line)-len(line.lstrip())
        chunk=[line.strip()]
        if not m:
            for s in lines[j+1:]:
                if len(s)-len(s.lstrip()) <= depth:break
                chunk.append(s.strip())
        rows.append([j+1,form,title.strip(),line.split()[0],prompt[1] if prompt else '',
                     get('QuestionId'),get('VarStoreId'),get('VarOffset'),'\n'.join(chunk)])
    return rows

def generate():
    index={}
    for v in versions:
        rows=parse(v)
        print(v, sum(r[3]=='Form' for r in rows),'forms,',sum(bool(r[5]) for r in rows),'questions')
        for row in rows:index.setdefault(tuple(row),[]).append(v)
    records=[[','.join(vs),*row] for row,vs in index.items()]
    with (here/'forms.jsonl').open('w',encoding='utf8') as f:
        for r in records:
            f.write(json.dumps(dict(zip('versions line form_id form kind prompt question_id store offset source'.split(),r)),ensure_ascii=False)+'\n')
    with (here/'308-reference.tsv').open() as f:
        mods=list(csv.DictReader(f,delimiter='\t'))
    for i,m in enumerate(mods):
        records.append(['308',i+2,m['Section_hex'],m['Kind'],'Module',m['Module'],m['FFS_GUID'],'','',json.dumps(m,indent=2),''])
    payload=json.dumps(records,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')
    (here/'index.html').write_text((here/'template.html.in').read_text(encoding='utf8').replace('/*DATA*/',payload),encoding='utf8')
    print(len(index),'IFR records,',len(mods),'module hashes')
if __name__=='__main__': generate()
