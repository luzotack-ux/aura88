from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]; html=(root/'Preview.html').read_text()
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox']);p=b.new_page(viewport={'width':1360,'height':850});errors=[];p.on('pageerror',lambda e: errors.append(str(e)));p.set_content(html);p.wait_for_timeout(300);p.locator('#releaseContinue').click();
 for lang in ['en','ru']:
  if lang=='ru':p.locator('#language').click()
  print(lang,p.evaluate('''() => Object.fromEntries([...document.querySelectorAll('.bar,.smart,.bands,.status')].map(r=>[r.className,[r.clientWidth,r.scrollWidth,[...r.children].filter(e=>e.getBoundingClientRect().right>r.getBoundingClientRect().right+1).map(e=>e.id)]]))'''))
  p.locator('.plugin').screenshot(path=str(root / f'Preview-{lang.upper()}.png'))
  assert p.locator('#clean').is_visible();before=p.locator('#clean').get_attribute('class');p.locator('#clean').click();assert p.locator('#clean').get_attribute('class')!=before;p.locator('#clean').click()
  p.locator('#tone').click();assert 'on' in p.locator('#tone').get_attribute('class');p.locator('#tone').click()
  p.locator('#learn').click();assert 'VST3' in p.locator('#status').inner_text()
 assert not errors,errors
 print('PASS preview EN/RU switches, analysis status, no JS exceptions');b.close()
