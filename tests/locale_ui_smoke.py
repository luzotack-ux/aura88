from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
html=(root/'Preview.html').read_text()
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox'])
    p=browser.new_page(viewport={'width':1024,'height':650}); errors=[]
    p.on('pageerror',lambda e: errors.append(str(e)))
    import json
    def load(store):
        init="<script>window.testStore="+json.dumps(store)+";Object.defineProperty(window,'localStorage',{configurable:true,value:{getItem:k=>window.testStore[k]??null,setItem:(k,v)=>window.testStore[k]=v}})</script>"
        p.set_content(html.replace('<script>',init+'<script>',1))
    load({})
    assert p.locator('#releaseOverlay').is_visible()
    assert p.locator('#releaseTitle').inner_text()=="What's new"
    p.locator('#releaseLanguage').click()
    assert p.locator('#releaseTitle').inner_text()=='Что нового'
    assert p.locator('#releaseContinue').inner_text()=='ПРОДОЛЖИТЬ'
    assert p.locator('#learn').inner_text()=='АНАЛИЗ'
    p.locator('.plugin').screenshot(path=str(root.parent/'AuraEQ-0.6.2-WhatsNew-RU.png'))
    p.locator('#releaseContinue').click()
    assert not p.locator('#releaseOverlay').is_visible()
    p.locator('#gain').fill('-3.2');p.locator('#gain').press('Tab')
    before=p.evaluate('snap()'); sel=p.locator('#type').input_value()
    p.locator('#language').click()
    assert p.locator('#learn').inner_text()=='ANALYZE'
    assert p.evaluate('snap()')==before and p.locator('#type').input_value()==sel
    p.locator('#release').click();assert p.locator('#releaseTitle').inner_text()=="What's new"
    p.locator('.plugin').screenshot(path=str(root.parent/'AuraEQ-0.6.2-WhatsNew-EN.png'))
    p.keyboard.press('Escape');assert not p.locator('#releaseOverlay').is_visible()
    p.locator('#language').click();store=p.evaluate('window.testStore');p.close();p=browser.new_page(viewport={'width':1024,'height':650});p.on('pageerror',lambda e: errors.append(str(e)));load(store)
    assert p.locator('#learn').inner_text()=='АНАЛИЗ'
    assert not p.locator('#releaseOverlay').is_visible()
    p.locator('#learn').click();assert p.locator('#status').inner_text()=='Анализ доступен только в VST3'
    p.locator('#language').click();assert p.locator('#status').inner_text()=='Analyze is available in the VST3 only'
    assert not errors,errors
    print('PASS Chromium: RU/EN in both locations, live text, EQ state unchanged, language persisted using storage double, localized status, no repeated release notes, Escape, no JS errors')
    browser.close()
