"""build.py page.html plan.svg out/ : the project site, from the showcase page plus the technical sections in tech.html."""
import re, sys, html
base, plan, out = sys.argv[1:4]; s = open(base).read(); T = open("tech.html").read()
def R(a, b, n=1):
    global s; assert s.count(a) == n, (s.count(a), a[:80]); s = s.replace(a, b)
def cut(a, b):                                             # take out s[a:b) and return it
    global s; i = s.index(a); j = s.index(b, i); q = s[i:j]; s = s[:i] + s[j:]; return q
KW = r"\b(?:inline|void|const|constexpr|static|auto|for|if|return|struct|double|float|int|unsigned|size_t|new|true|false|export|def|import|cd)\b"
def code(m):
    t = html.escape(html.unescape(m.group(1).strip("\n")), quote=False); o = []
    for q in re.split(r"(//[^\n]*|(?:^|(?<=\s))#[^\n]*|\"[^\"\n]*\")", t):
        if q.startswith(("//", "#")): o.append(f"<i>{q}</i>")
        elif q.startswith('"'): o.append(q)
        else: o.append(re.sub(rf"({KW})|((?<![\w.])\d*\.?\d+(?:e-?\d+)?f?\b)", lambda k: f"<b>{k[1]}</b>" if k[1] else f"<u>{k[2]}</u>", q))
    return '<pre tabindex="0"><code>' + "".join(o) + "</code></pre>"
T = re.sub(r"<code-block>(.*?)</code-block>", code, T, flags=re.S); P = dict(re.findall(r"<!--=(\w+)-->(.*?)(?=<!--=|\Z)", T, flags=re.S))
s = re.sub(r'<meta name="claude:search"[^>]*>\n', "", s); s = re.sub(r'<link rel="preconnect"[^>]*>\n<link rel="stylesheet"[^>]*>\n', P["head"], s); R("<title>Painted Ladies rebuilt</title>", "<title>Painted Ladies, rebuilt in C++ and rendered in Arnold</title>")
R("<h1>Six Painted Ladies, rebuilt in code</h1>", "<h1>Six Painted Ladies, rebuilt in code</h1>"); s = re.sub(r'<dl class="nums">.*?</dl>', P["nums"], s, flags=re.S)
second = cut('<section class="band" style="background:var(--mist)"><div class="wrap">\n <h2>The same street', "<style>\n.views{"); views = cut("<style>\n.views{", "<style>\n.made{"); made = cut("<style>\n.made{", "<style>\n.trees{"); trees = cut("<style>\n.trees{", "<style>\n.two{"); two = cut("<style>\n.two{", "<style>\nfooter{")
trees = trees.replace("<h2>The trees", '<h2 id="trees">The trees').replace("</div></section>", P["treetech"] + "</div></section>")
two = two.replace("<h2>How close", '<h2 id="close">How close')
body = P["film"] + second + P["cameras"].replace("<!--PLAN-->", open(plan).read()) + P["geometry"] + trees + P["light"] + P["fit"] + P["render"] + views + two + P["run"]
i = s.index("<style>\nfooter{"); s = s[:i] + body + s[i:]; R("Rendered with Autodesk Arnold.</p>", P["foot"].strip() + "</p>")
left = re.findall(r"<!--=?\w+-->", s); assert not left, left
open(out + "/index.html", "w").write(s); print(len(s) // 1024, "KB")
