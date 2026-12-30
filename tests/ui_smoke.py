from playwright.sync_api import sync_playwright
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'Preview.html'
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox'])
    page=browser.new_page(viewport={'width':1024,'height':650},device_scale_factor=1)
    errors=[];page.on('pageerror',lambda e: errors.append(str(e)))
    page.set_content(p.read_text());page.wait_for_timeout(500);page.locator('#releaseContinue').click()
    assert page.locator('.plugin').bounding_box()['width']==800
    assert page.locator('.plugin').bounding_box()['height']==440
    assert page.locator('#pre').get_attribute('class') in (None,'')
    assert page.locator('#post').get_attribute('class')=='on'
    page.locator('#tone').click();assert 'on' in page.locator('#tone').get_attribute('class')
    page.locator('#tone').click();assert 'on' not in (page.locator('#tone').get_attribute('class') or '')
    page.locator('#clean').click();assert 'on' not in (page.locator('#clean').get_attribute('class') or '')
    page.locator('#undo').click();assert 'on' in page.locator('#clean').get_attribute('class')
    page.locator('#redo').click();assert 'on' not in (page.locator('#clean').get_attribute('class') or '')
    page.locator('#clean').click();page.locator('#enabled').click();assert '-' in page.locator('#nums button').nth(3).inner_text();page.locator('#add').click();assert page.locator('#bandname').inner_text()=='BAND 6'
    page.locator('#remove').click();assert page.locator('#nums button').nth(5).inner_text()=='6'
    page.locator('#delta').click();page.locator('#ab').click();assert 'on' in page.locator('#delta').get_attribute('class');page.locator('#delta').click()
    page.close();page=browser.new_page(viewport={"width":1024,"height":650},device_scale_factor=1);page.on("pageerror",lambda e: errors.append(str(e)));page.set_content(p.read_text());page.wait_for_timeout(500);page.locator('#releaseContinue').click()
    # second page gets a fresh JavaScript realm
    # hover a valid peak, then pin it
    graph=page.locator('#graph').bounding_box();page.mouse.move(graph['x']+graph['width']*.74,graph['y']+graph['height']*.5);page.wait_for_timeout(100)
    page.screenshot(path=str(p.with_name('Preview-smoke.png')))
    page.locator('#learn').click();assert 'VST3 only' in page.locator('#status').inner_text()
    assert not errors,errors
    print('PASS Chromium: 800×440 layout, default POST, Clean, Undo, Redo, disable vs delete, free slot, Delta/A-B isolation, no JS page errors.')
    browser.close()
