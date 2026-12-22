from pathlib import Path
import json,zipfile
b=Path('build')
info=json.loads((b/'info.json').read_text())
Path('Controls.md').write_text('# InfeKt 0.2.1\n\n|Page|K1|K2|K3|\n|---|---|---|---|\n'+''.join('|'+str(i+1)+' '+t+'|'+n.replace(' ','|')+'|\n' for i,(t,n,_) in enumerate(info['pages']))+'\n## Factory banks\n\n|A|B|\n|---|---|\n'+''.join('|'+a+'|'+c+'|\n' for a,c in zip(info['titles'][:128],info['titles'][128:])))
# Include only project inputs. Never include local card libraries or build caches.
roots = ['cart','docs','factory','fonts','mpc','sdk','src','tools']
allowed = {'.inc','.md','.txt','.c','.h','.cpp','.py','.cjs','.sh','.json','.lock','.html','.png','.ttf','.syx'}
def keep(f):
    return (f.is_file() and not f.is_symlink() and
            not any(x.startswith('.') or x=='__pycache__' for x in f.parts) and
            (f.suffix in allowed or f.name.startswith('LICENSE')))
sources = sorted([f for f in Path('.').iterdir() if keep(f)] +
                 [f for r in roots for f in Path(r).rglob('*') if keep(f)] + [Path('.gitignore')])
def archive(dest,files):
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED) as z:
        for file,path in files:
            z.write(file,path)
    with zipfile.ZipFile(dest) as z:
        assert z.testzip() is None
source=b/'InfeKt-Source-0.2.1.zip'
archive(source,[(f,'InfeKt-Sample/'+str(f)) for f in sources])
plugin=b/'CartRack - VST - InfeKt'
names=['infekt.so','plugin.json','sample-pages.json','dial.png']+[f'{i}.png' for i in range(17)]
docs=[(f,f) for f in sources if f.suffix in ['.md','.txt','.png'] or f.name.startswith('LICENSE')]
archive(b/'InfeKt-Sample-0.2.1.zip',[(plugin/n,(plugin/n).relative_to(b)) for n in names]+docs+[(source,source.name)])
