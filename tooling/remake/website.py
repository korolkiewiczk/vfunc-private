"""Generate the shared presentation without replacing game-specific input."""
import argparse
import html
import json
from pathlib import Path
import re

def render(project, output, configuration='Release'):
    cfg = json.loads((project/'project.json').read_text(encoding='utf-8'))
    ident = cfg['id']
    title = html.escape(cfg['title'])
    content = (project/'web/content.html').read_text(encoding='utf-8')
    adapter = (Path(__file__).parent/'site/viewport.js').read_text(encoding='utf-8') + '\n' + (project/'web/game-adapter.js').read_text(encoding='utf-8')
    # Explicit adapter sections keep diagnostics out of production output.
    def diagnostic_section(match):
        branches = match.group(1).split('// #else', 1)
        return branches[0] if configuration == 'Debug' else (branches[1] if len(branches) == 2 else '')
    adapter = re.sub(r'// #if GAME_DIAGNOSTICS\s*\n(.*?)// #endif[^\n]*',
                     diagnostic_section, adapter, flags=re.S)
    def link(suffix,label):
        name = ident+'-'+suffix+'.zip'
        return f'<a download href="downloads/{name}">{label} <span class="file-size" data-file="{name}"></span></a>'
    cards = '<div class="downloads">'
    for heading,body in [
        ('Oryginalna gra','<p>Oryginalna wersja gry do uruchomienia w środowisku DOS.</p>'+link('original','Pobierz ZIP')),
        ('Remake · DOS32','<p>Remake dla DOS wraz z plikami potrzebnymi do uruchomienia.</p>'+link('dos32','Pobierz ZIP')),
        ('Remake · Windows','<p>Gotowa do uruchomienia wersja remake’u. 32-bit: Windows XP SP3 i nowsze, CPU z SSE2. 64-bit: Windows 10 i nowsze.</p><div class="download-links">'+link('windows-x86','32-bit')+link('windows-x64','64-bit')+'</div>'),
        ('Źródła remake’u','<p>Kod, zasoby i narzędzia budowania z automatycznym bootstrapem.</p>'+link('source','Pobierz ZIP'))]:
        cards += f'<article class="download"><h3>{heading}</h3>{body}</article>'
    content = content.replace('{{DOWNLOADS}}',cards+'</div>')
    css = (Path(__file__).parent/'site/theme.css').read_text(encoding='utf-8')
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text(f'<!doctype html>\n<html lang="pl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><title>{title} — zagraj i pobierz</title><style>{css}</style></head><body><main>{content}</main><script>{adapter}</script>\n{{{{{{ SCRIPT }}}}}}\n</body></html>\n',encoding='utf-8')

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--config',default='Release')
    args=parser.parse_args();render(args.project,args.output,args.config)
