"""Check glyphs used by our UI or regenerate assets/ac/Chinese.ttf from Google Fonts Noto Sans SC."""
from pathlib import Path
from fontTools.ttLib import TTFont
import sys,hashlib
root=Path(__file__).resolve().parents[1]
output=root/'assets/ac/Chinese.ttf'
chars={ord(c) for path in (root/'src/overlay').glob('*.cpp') for c in path.read_text(encoding='utf-8-sig',errors='ignore') if 0x2000<=ord(c)<=0xffef}
if len(sys.argv)>1:
    from fontTools import subset
    from fontTools.varLib.instancer import instantiateVariableFont
    source=Path(sys.argv[1]); assert hashlib.sha256(source.read_bytes()).hexdigest()=='a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da'
    font=TTFont(source)
    ss=subset.Subsetter();ss.populate(unicodes=chars|set(range(32,127))|{183,176});ss.subset(font)
    instantiateVariableFont(font,{'wght':450},inplace=True)
    for i,name in [(1,'Room UI SC'),(2,'Regular'),(3,'Room UI SC 1.0'),(4,'Room UI SC Regular'),(6,'RoomUI-SC-Regular')]:font['name'].setName(name,i,3,1,1033)
    font.save(output)
missing=chars-set(TTFont(output).getBestCmap())
if missing: raise ValueError(missing)
print('All',len(chars),'non-Latin UI codepoints covered')
