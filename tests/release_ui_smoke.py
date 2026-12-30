from playwright.sync_api import sync_playwright
from pathlib import Path
root=Path(__file__).resolve().parents[1]
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox'])
    p=b.new_page(viewport={'width':1024,'height':650}); errors=[]
    p.on('pageerror',lambda e: errors.append(str(e)))
    # Browser sandbox forbids navigation; inject a storage double to exercise persistence logic.
    html=(root/'Preview.html').read_text()
    def load(seen=False):
        init="<script>Object.defineProperty(window,'localStorage',{configurable:true,value:{getItem:()=>"+('"1"' if seen else 'null')+",setItem:(k,v)=>window.testStored=v}})</script>"
        p.set_content(html.replace('<script>',init+'<script>',1))
    load();assert p.locator('#releaseOverlay').is_visible()
    p.locator('.plugin').screenshot(path=str(root.parent/'AuraEQ-0.6.2-WhatsNew-test.png'))
    p.locator('#releaseContinue').click();assert not p.locator('#releaseOverlay').is_visible()
    assert p.evaluate('window.testStored')=='1'
    p.close();p=b.new_page(viewport={'width':1024,'height':650});p.on('pageerror',lambda e: errors.append(str(e)));load(True);assert not p.locator('#releaseOverlay').is_visible()
    p.locator('#release').click();assert p.locator('#releaseOverlay').is_visible()
    p.keyboard.press('Escape');assert not p.locator('#releaseOverlay').is_visible()
    p.locator('#release').click();p.locator('#releaseX').click();assert not p.locator('#releaseOverlay').is_visible()
    assert not errors,errors
    print('PASS release dialog: first open, dismiss, simulated stored version, manual reopen, Escape, close, no JS errors');b.close()
