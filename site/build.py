"""Build only the public preview. No BIOS files, machine identity or network."""
import json
from pathlib import Path
from preview import preview
here=Path(__file__).resolve().parent
def build():
    out=here.parent/'build/pages'
    out.mkdir(parents=True,exist_ok=True)
    source=(here/'index.html.in').read_text(encoding='utf-8')
    labels=json.loads((here/'locales.json').read_text(encoding='utf-8'))
    assert set(labels)=={'en','zh','ja'}
    assert all(d.keys()==labels['en'].keys() and len(d['slots'])==4 and len(d['faq'])==3 for d in labels.values())
    payload=json.dumps(labels,ensure_ascii=False).replace('<',r'\u003c')
    page=source.replace('/*STRINGS*/',payload).replace('<!--PREVIEW-->',preview())
    (out/'index.html').write_text(page,encoding='utf-8')
    (out/'.nojekyll').touch()
    print(out/'index.html')
if __name__=='__main__':build()
