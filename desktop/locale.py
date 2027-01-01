from pathlib import Path
import re, json
here=Path(__file__).resolve().parent
ids={name:int(n) for name,n in re.findall(r'MID_(\w+)\s*=\s*(\d+)',Path('Texts/MIDs.h').read_text())}
strings={}
for row in (here/'ru.txt').read_text(encoding='utf-8-sig').splitlines():
    if not row or row.startswith('#'): continue
    keys,value=row.split(' ',1)
    if not value.strip() or re.search(r'!!transl|FIXME', value, re.I):
        raise ValueError(f'Unfinished Russian translation: {keys}')
    value=value.replace(r'\n','\r\n')
    for key in keys.split(','):
        number=int(key) if key.isdigit() else ids[key]
        if 5001<=number<=8225: raise ValueError(f"Campaign message in UI: {number}")
        if number in strings: raise ValueError(key)
        strings[number]=value
for i,key in enumerate('0123456789./*-+'):
    strings[755+i]='Num '+key
# These placeholders are replaced by the engine after message lookup.
for number,expected in {1995:['end'], 1998:['now','total'],
                        2000:['fileBase','fileSelected'], 2001:['file']}.items():
    if sorted(re.findall(r'%(\w+)%', strings[number])) != sorted(expected):
        raise ValueError(f'Invalid placeholders in Russian message {number}')
with open('translations.inc','w',encoding='utf8') as out:
    for number,value in sorted(strings.items()):
        out.write('{%d,L%s},\n'%(number,json.dumps(value)))
