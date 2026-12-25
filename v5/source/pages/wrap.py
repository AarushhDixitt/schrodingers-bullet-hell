# Wraps the built game (dist/schrodinger.html) for GitHub Pages: doctype, link previews, the app manifest and the offline worker.
# usage: python3 pages/wrap.py dist/schrodinger.html out/v5/index.html ../
import os, sys
src, out, up = sys.argv[1], sys.argv[2], sys.argv[3]   # up: path from the page to the site root ('../' for v5/, '' for the root)
SITE = 'https://aarushhdixitt.github.io/schrodingers-bullet-hell/'
DESC = 'A bullet hell where you are a cat in quantum superposition. Split into many copies, fold back into one, and survive being measured.'
def head(url_path, title):
    return f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="description" content="{DESC}">
<meta name="theme-color" content="#0c0a18">
<meta property="og:type" content="website">
<meta property="og:site_name" content="Schrödinger's Bullet Hell">
<meta property="og:title" content="{title}">
<meta property="og:description" content="{DESC}">
<meta property="og:url" content="{SITE}{url_path}">
<meta property="og:image" content="{SITE}og.jpg">
<meta property="og:image:width" content="1200">
<meta property="og:image:height" content="630">
<meta property="og:image:alt" content="A neon cat rising out of an open box as a wave, with four smaller cats inside it">
<meta name="twitter:card" content="summary_large_image">
<meta name="twitter:title" content="{title}">
<meta name="twitter:description" content="{DESC}">
<meta name="twitter:image" content="{SITE}og.jpg">
<link rel="manifest" href="{up}manifest.webmanifest">
<link rel="apple-touch-icon" href="{up}icons/apple-touch-icon.png">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<meta name="apple-mobile-web-app-title" content="Schrödinger">
'''
REG = lambda up: f'''<script>if ('serviceWorker' in navigator && (location.protocol === 'https:' || location.hostname === 'localhost')) addEventListener('load', () => navigator.serviceWorker.register('{up}sw.js', {{ scope: '{up or './'}' }}).catch(() => {{}}));</script>'''
mode = sys.argv[4] if len(sys.argv) > 4 else 'game'
s = open(src, encoding='utf-8').read()
if mode == 'game':
    up6 = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'update.html'), encoding='utf-8').read()  # offers v6 in installed apps
    page = head(os.path.basename(os.path.dirname(os.path.abspath(out))) + '/', "Schrödinger's Bullet Hell") + up6 + s + '\n' + REG(up) + '\n</html>\n'
else:  # the version picker: it already has its own doctype and head; add the extra tags after <title>
    i = s.index('</title>') + len('</title>')
    extra = head('', "Schrödinger's Bullet Hell").split('<meta name="description"', 1)[1]
    s = s[:i] + '\n<meta name="description"' + extra + s[i:]
    s = s.replace('</body></html>', REG(up) + '\n</body></html>')
    page = s
open(out, 'w', encoding='utf-8').write(page)
print('wrote', out, len(page))
