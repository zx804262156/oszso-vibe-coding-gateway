// Render the firmware's exact HTML with isolated API fixtures (no device writes).
// Usage: node scripts/check_web.cjs <path-to-playwright>
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { chromium } = require(process.argv[2] || 'playwright');
const root = path.resolve(__dirname, '..');
const source = name => fs.readFileSync(path.join(root, 'src', name), 'utf8');
const raw = (name, symbol, delimiter = 'HTML') => {
  const text = source(name), start = text.indexOf(`R"${delimiter}(`, text.indexOf(symbol));
  assert(start >= 0, symbol);
  const offset = start + delimiter.length + 3;
  return text.slice(offset, text.indexOf(`)${delimiter}"`, offset));
};
const html = raw('web_ui.h', 'INDEX_HTML') + raw('web_ui_extra.h', 'WEB_UI_EXTRA_PREFIX') +
  raw('remote_user_asset.h', 'REMOTE_USER_PNG_B64', 'BASE64') + raw('web_ui_extra.h', 'WEB_UI_EXTRA_SUFFIX') +
  raw('web_theme_dark.h', 'WEB_UI_DARK_OVERRIDE') + raw('web_console.h', 'WEB_CONSOLE') + '</body></html>';
const buttons = Object.fromEntries(['POWER','VOICE','UP','DOWN','LEFT','RIGHT','OK','BACK','HOME','MENU','VOL_UP','VOL_DOWN','TV'].map(b => [b, {short:'NONE',long:'NONE',repeat:false}]));
Object.assign(buttons, {POWER:{short:'KEY_ESC'},VOICE:{short:'CUSTOM:CTRL+SHIFT+D'},UP:{short:'KEY_UP'},DOWN:{short:'KEY_DOWN'},LEFT:{short:'KEY_LEFT'},RIGHT:{short:'KEY_RIGHT'},OK:{short:'KEY_ENTER'},VOL_UP:{short:'MEDIA_VOL_UP',repeat:true},VOL_DOWN:{short:'MEDIA_VOL_DOWN',repeat:true}});
// Synthetic identifiers only; screenshots must not expose the developer's devices.
const state = { ble:'connected',target:'02:00:00:00:00:01',batteryKnown:true,battery:55,usbStarted:true,usbMounted:true,uacReady:true,voiceReady:true,audioSampleRate:16000,audioPackets:1280,audioDropped:0 };
const profiles = {active:'p0',profiles:[{id:'p0',name:'Vibe Coding'},{id:'p1',name:'桌面控制'}]};
const logs = ['12s  蓝牙已连接，HID 就绪','13s  USB 麦克风已就绪','15s  ATVV 音频流结束'];
const led = {enabled:true,pin:48,brightness:18,state:'off',voice:{color:'#00FF00',brightness:18},key:{color:'#0000FF',brightness:18}};
const gpt={enabled:true,state:'idle',received:0,hasReceived:false,effects:Object.fromEntries(['working','approval','completed','stopped'].map(s=>[s,{color:'#3478FF',brightness:18,mode:s==='working'?'breathe':'flash',on_ms:200,off_ms:300,pause_ms:0,period_ms:2000,duration_ms:3000,count:6,repeat:['working','approval'].includes(s)}]))};
(async()=>{
  const browser = await chromium.launch({headless:true,channel:'msedge'});
  try {
    const page = await browser.newPage({viewport:{width:1536,height:1050},deviceScaleFactor:1});
    const errors=[],requests=[],ledTests=[];
    page.on('pageerror',e=>errors.push(e.message));
    await page.route('http://gateway.test/**',async route=>{
      const req=route.request(),url=new URL(req.url()),body=req.postDataJSON?.();
      requests.push(url.pathname);
      if(url.pathname==='/')return route.fulfill({contentType:'text/html; charset=utf-8',body:html});
      let data={ok:true};
      if(url.pathname==='/api/status') data=state;
      if(url.pathname==='/api/mapping'){if(req.method()==='POST')Object.assign(buttons,body.buttons);else data={buttons};}
      if(url.pathname==='/api/profiles') data=profiles;
      if(url.pathname==='/api/profiles/select')profiles.active=body.id;
      if(url.pathname==='/api/profiles/create'){profiles.profiles.push({id:'p2',name:body.name});profiles.active='p2';data={ok:true,id:'p2'};}
      if(url.pathname==='/api/profiles/delete'){profiles.profiles=profiles.profiles.filter(p=>p.id!==body.id);profiles.active='p0';}
      if(url.pathname==='/api/wifi')data={connected:true,savedSsid:'Example-WiFi',ip:'192.0.2.10',apIp:'192.168.4.1',apSsid:'OSZSO-VibeCoding'};
      if(url.pathname==='/api/logs')data=logs;
      if(url.pathname==='/api/led'){if(req.method()==='POST')Object.assign(led,body);data=led;}
      if(url.pathname==='/api/led/test')ledTests.push(body.target);
      if(url.pathname==='/api/gpt')data=gpt;
      if(url.pathname==='/api/gpt/config'){Object.assign(gpt,body);data=gpt;}
      if(url.pathname==='/api/gpt/preview'){gpt.preview=body.state!=='cancel';data=gpt;}
      if(url.pathname==='/api/devices'||url.pathname==='/api/wifi/networks')data=[];
      await route.fulfill({contentType:'application/json',body:JSON.stringify(data)});
    });
    await page.goto('http://gateway.test/');
    await page.waitForSelector('.mapping-card');
    await page.waitForFunction(()=>document.querySelector('#status-battery').textContent==='55%');
    assert.equal(await page.locator('.mapping-card').count(),13);
    assert.equal(await page.locator('.console-status button').count(),4);
    assert.equal(await page.locator('.mapping-wires').count(),0);
    assert.equal(await page.locator('.mapping-actions').filter({hasText:'双击'}).count(),0);
    assert.equal(await page.locator('.mapping-key-icon svg').count(),13);
    for (const card of await page.locator('.mapping-card').all()) {
      assert.equal(await card.locator('.mapping-action').count(),2);
    }
    await page.screenshot({path:path.join(root,'assets/web-console-desktop.png'),fullPage:true});
    await page.locator('[data-map-card="VOICE"] [data-edit="short"]').click();
    assert.equal(await page.locator('#editTitle').textContent(),'语音键：按住说话');
    assert.equal(await page.locator('#short option').count(),2,'voice editor only allows none or a custom hold shortcut');
    assert(!await page.locator('#long').isVisible(),'voice must not offer a separate long gesture');
    assert(!await page.locator('#repeat').isVisible(),'voice must not repeat the shortcut');
    await page.locator('#short').selectOption('CUSTOM');
    await page.locator('#shortCtrl').check();
    await page.locator('#shortShift').check();
    await page.locator('#shortKey').selectOption('D');
    await page.locator('#dlg button.primary').click();
    await page.waitForFunction(()=>!document.querySelector('#dlg').open);
    assert.deepEqual(buttons.VOICE,{short:'CUSTOM:CTRL+SHIFT+D',long:'NONE',repeat:false});
    await page.locator('[data-map-card="OK"] [data-edit="short"]').click();
    assert(await page.locator('#dlg').isVisible());
    assert(await page.locator('#long').isVisible(),'ordinary keys retain long-press configuration');
    assert(await page.locator('#repeat').isVisible());
    await page.locator('#short').selectOption('CUSTOM');
    await page.locator('#shortCtrl').check();
    await page.locator('#shortShift').check();
    await page.locator('#shortKey').selectOption('D');
    await page.locator('#dlg button.primary').click();
    await page.waitForFunction(()=>document.querySelector('[data-map-card="OK"] .mapping-action span').textContent==='CTRL+SHIFT+D');
    assert.equal(buttons.OK.short,'CUSTOM:CTRL+SHIFT+D');
    await page.locator('[data-page="profiles"]').click();
    await page.locator('#consoleProfiles').selectOption('p1');
    await page.waitForFunction(()=>document.querySelector('#profileSelect').value==='p1');
    page.once('dialog',d=>d.accept('新工作流'));
    await page.locator('#consoleProfileCreate').click();
    await page.waitForFunction(()=>document.querySelector('#consoleProfiles').value==='p2');
    page.once('dialog',d=>d.accept());
    await page.locator('#consoleProfileDelete').click();
    await page.waitForFunction(()=>document.querySelector('#consoleProfiles').value==='p0');
    await page.locator('[data-page="link"]').click();
    assert(await page.locator('#ssid').isVisible());
    assert(!await page.locator('#mappingBoard').isVisible());
    await page.locator('[data-page="settings"]').click();
    await page.waitForFunction(()=>document.querySelector('#gptLive').textContent.includes('尚未收到'));
    assert.equal(await page.locator('#gptMcpUrl').inputValue(),'http://gateway.test/mcp');
    await page.locator('#gpt-approval-color').fill('#ff8800');
    await page.locator('#gpt-approval-mode').selectOption('flash');
    await page.locator('#gpt-approval-count').fill('3');
    await page.locator('#gpt-approval-on_ms').fill('120');
    await page.locator('#gpt-approval-off_ms').fill('80');
    await page.locator('#gpt-approval-repeat').uncheck();
    assert(!await page.locator('#gpt-approval-pause_ms').isVisible());
    await page.locator('#gpt-approval-level').evaluate(el=>{el.value='7';el.dispatchEvent(new Event('input',{bubbles:true}));});
    await page.locator('#gptSave').click();
    await page.waitForFunction(()=>document.querySelector('#gptMessage').textContent.includes('已保存'));
    assert.equal(gpt.effects.approval.color,'#ff8800');assert.equal(gpt.effects.approval.brightness,7);
    assert.equal(gpt.effects.approval.count,3);assert.equal(gpt.effects.approval.on_ms,120);assert.equal(gpt.effects.approval.off_ms,80);assert.equal(gpt.effects.approval.repeat,false);
    await page.locator('#gpt-completed-mode').selectOption('steady');
    assert(await page.locator('#gpt-completed-duration_ms').isVisible());
    assert(!await page.locator('#gpt-completed-count').isVisible());
    await page.locator('#gpt-completed-duration_ms').fill('700');
    await page.locator('#gpt-completed-test').click();
    await page.waitForFunction(()=>document.querySelector('#gptMessage').textContent.includes('正在测试'));
    assert.equal(gpt.effects.completed.duration_ms,700);
    await page.locator('#gpt-working-mode').selectOption('breathe');
    assert(await page.locator('#gpt-working-period_ms').isVisible());
    await page.locator('#gpt-stopped-mode').selectOption('off');
    assert(!await page.locator('#gpt-stopped-on_ms').isVisible());
    await page.waitForFunction(()=>document.querySelector('#ledPin').value==='48');
    assert(await page.locator('#ledEnabled').isChecked());
    await page.locator('#ledPin').selectOption('38');
    await page.locator('#voiceLedBrightness').evaluate(el=>{el.value='9';el.dispatchEvent(new Event('input',{bubbles:true}));});
    await page.locator('#keyLedBrightness').evaluate(el=>{el.value='3';el.dispatchEvent(new Event('input',{bubbles:true}));});
    await page.locator('#voiceLedColor').fill('#a020f0');
    await page.locator('#keyLedColor').fill('#00ffff');
    await page.locator('#ledSave').click();
    await page.waitForFunction(()=>document.querySelector('#ledMessage').textContent.includes('已保存'));
    assert.equal(led.pin,38);
    assert.deepEqual(led.voice,{color:'#a020f0',brightness:9});
    assert.deepEqual(led.key,{color:'#00ffff',brightness:3});
    assert.equal(await page.locator('#voiceLedBrightnessValue').textContent(),'9');
    assert.equal(await page.locator('#keyLedBrightnessValue').textContent(),'3');
    await page.locator('#voiceLedTest').click();
    await page.waitForFunction(()=>document.querySelector('#ledMessage').textContent.includes('语音灯常亮'));
    await page.locator('#keyLedTest').click();
    await page.waitForFunction(()=>document.querySelector('#ledMessage').textContent.includes('按键灯短闪'));
    assert.deepEqual(ledTests,['voice','key']);
    await page.locator('#voiceLedBrightness').evaluate(el=>{el.value='0';el.dispatchEvent(new Event('input',{bubbles:true}));});
    await page.locator('#ledSave').click();
    await page.waitForFunction(()=>document.querySelector('#ledMessage').textContent.includes('已保存'));
    assert.equal(led.voice.brightness,0);
    assert.equal(led.key.brightness,3,'voice brightness must not change key brightness');
    await page.locator('#ledTest').click();
    await page.waitForFunction(()=>document.querySelector('#ledMessage').textContent.includes('测试已开始'));
    assert(requests.includes('/api/led/test'));
    await page.locator('#ledEnabled').uncheck();
    await page.locator('#ledSave').click();
    await page.waitForFunction(()=>document.querySelector('#ledMessage').textContent.includes('已保存'));
    assert.equal(led.enabled,false);
    const testsBeforeDisable=ledTests.length;
    await page.locator('#ledTest').click();
    await page.waitForFunction(()=>document.querySelector('#ledMessage').textContent.includes('请先启用'));
    assert.equal(ledTests.length,testsBeforeDisable,'disabled LEDs must not run tests');
    await page.screenshot({path:path.join(root,'assets/web-console-settings.png'),fullPage:true});
    await page.getByRole('button',{name:'打开键盘测试'}).click();
    assert(await page.locator('#testDlg').isVisible());
    await page.locator('#testDlg button.secondary').click();
    await page.locator('[data-page="logs"]').click();
    assert(await page.locator('#logs').isVisible());
    await page.locator('[data-page="keys"]').click();
    await page.locator('#consoleLogsEnabled').uncheck();
    await page.waitForTimeout(300);
    const n=requests.filter(p=>p==='/api/logs').length;
    await page.waitForTimeout(2100);
    assert.equal(requests.filter(p=>p==='/api/logs').length,n,'paused logs must not poll');
    state.battery=0;
    await page.waitForFunction(()=>document.querySelector('#status-battery').textContent==='0%');
    state.lastButton='UP';
    await page.waitForSelector('[data-map-card="UP"].live');
    state.lastButton='';
    for(const width of [1536,1280,1150,1101,1100,1000,851,850,800,760,601,600,390,360,320]){
      await page.setViewportSize({width,height:1000});
      await page.waitForTimeout(150);
      const sizes=await page.evaluate(()=>({width:innerWidth,scroll:document.documentElement.scrollWidth}));
      assert(sizes.scroll<=sizes.width,`page overflow at ${width}: ${sizes.scroll}`);
      const layout = await page.locator('.mapping-card').evaluateAll(cards => cards.map(card => {
        const r=card.getBoundingClientRect(),icon=card.querySelector('.mapping-key-icon').getBoundingClientRect();
        return {name:card.dataset.mapCard,x:r.x,y:r.y,right:r.right,bottom:r.bottom,width:r.width,height:r.height,iconWidth:icon.width};
      }));
      for (let i=0;i<layout.length;i++) {
        const a=layout[i];
        assert(a.iconWidth>=24,`icon too small at ${width}: ${a.name}`);
        assert(a.x>=0 && a.right<=width,`card outside viewport at ${width}: ${a.name}`);
        for(let j=i+1;j<layout.length;j++){
          const b=layout[j];
          assert(!(a.x<b.right-1 && a.right>b.x+1 && a.y<b.bottom-1 && a.bottom>b.y+1),`overlapping cards at ${width}: ${a.name}/${b.name}`);
        }
      }
      if(width===800)await page.screenshot({path:path.join(root,'assets/web-console-tablet.png'),fullPage:true});
      if(width===390)await page.screenshot({path:path.join(root,'assets/web-console-mobile.png'),fullPage:true});
      await page.locator('[data-page="settings"]').click();
      const settingsWidth=await page.evaluate(()=>document.documentElement.scrollWidth);
      assert(settingsWidth<=width,`LED settings overflow at ${width}: ${settingsWidth}`);
      await page.locator('[data-page="keys"]').click();
    }
    assert.deepEqual(errors,[]);
    console.log('PASS: 15 viewport widths (320-1536px), no overlapping cards, 24px SVG icons, two actions per key, no wires/double-click, shortcut save, profiles, tabs, keyboard test, logs, 0% battery and live key highlight.');
  } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
