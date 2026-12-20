"""Exercise the actual packaged UI with synthetic Android callbacks."""
import json, os, struct, tempfile, zipfile
from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parent.parent
apk=root/'build'/'WolfGrid-Mobile-v2.0.apk'
tmp=tempfile.TemporaryDirectory()
with zipfile.ZipFile(apk) as z:
    assert z.testzip() is None
    info=z.getinfo('resources.arsc')
    z.fp.seek(info.header_offset+26)
    a,b=struct.unpack('<HH',z.fp.read(4))
    assert info.compress_type==0 and (info.header_offset+30+a+b)%4==0
    assert z.read('classes.dex').startswith(b'dex\n')
    for name in z.namelist():
        if name.startswith('assets/'):
            assert (root/name).read_bytes()==z.read(name)
            z.extract(name,tmp.name)
url=(Path(tmp.name)/'assets/index.html').as_uri()
example=dict(total=7800000000,free=2940000000,disk=120000000000,avail=73200000000,battery=79,mv=3900,plug=False,rx=950000,tx=129000,temp=31.6,apps=[],access='off')
with sync_playwright() as p:
    b=p.chromium.launch(executable_path=os.environ.get('CHROME'),args=['--enable-unsafe-swiftshader','--use-gl=angle','--use-angle=swiftshader','--ignore-gpu-blocklist'])
    errors=[]
    for w,h in [(412,870),(850,390),(320,620),(360,720)]:
        t=b.new_page(viewport={'width':w,'height':h},has_touch=True)
        t.on('pageerror',lambda e:errors.append(str(e)))
        t.on('console',lambda m:errors.append(m.text) if m.type=='error' else None)
        t.add_init_script('window.requestAnimationFrame = cb => {window.nextFrame=cb;return 1}')
        if w==320:t.add_init_script('HTMLCanvasElement.prototype.getContext=()=>null')
        if w==360:t.add_init_script("""const orig=HTMLCanvasElement.prototype.getContext;
            HTMLCanvasElement.prototype.getContext=function(kind,...args){return kind==='webgl2'?null:orig.call(this,kind,...args)}""")
        t.goto(url)
        def js(cmd):return t.evaluate(cmd)
        def click(sel):js('document.querySelector('+json.dumps(sel)+').click()')
        def pulse(data):js('pulse('+json.dumps(data)+')')
        pulse(example)
        assert js("document.querySelector('#status').textContent")=='LIVE'
        assert js("document.querySelector('.value').textContent")=='62%'
        assert js('illumination(12)[0]===1 && illumination(1)[1]===1 && illumination(18)[0]===0')
        click('#options'); click('[data-rain="2"]'); click('[data-light="3"]')
        assert js('weather===2 && skyMode===3')
        click('#pup');click('#traffic')
        assert js('wolf.hidden && !flights')
        click('#wall');assert js('!document.querySelector("#notice").hidden')
        js("applyScene('321101')")
        click('#close');click('#wolf')
        assert js("actionUntil>time && !wolf.hidden && flights")
        js("time=1.3")
        if w>360:
            assert js('!!render')
            js('nextFrame(1000)')
            assert js('!!render && world.getContext("webgl2").getError()===0')
            assert js("document.querySelectorAll('.tag:not([hidden])').length>0")
            assert js("document.querySelector('nav').getBoundingClientRect().bottom<=document.querySelector('footer').getBoundingClientRect().top")
            for mode in ['air','tour','sky']:
                click('[data-mode='+mode+']')
                assert js('mode')==mode
            t.touchscreen.tap(120,150)
            if js('!!panel'):js('window.back()')
            t.mouse.move(150,130);t.mouse.down();t.mouse.move(220,170);t.mouse.up()
            assert js('mode')=='free'
            click('#options');click('.pref:nth-of-type(5)');assert js('eco')
            click('.pref:nth-of-type(6)');assert js('bare')
            js('window.back()');assert not js('bare')
        else:
            js('nextFrame(1000)')
            assert js('!render && world.hidden && !wolf.hidden')
            if w==360: assert js('!!rainCtx')
            if w==320: assert js('!rainCtx')
        click('#pause');pulse(dict(example,battery=5));assert js('metrics[1].v')==79
        click('#pause');pulse(dict(example,battery=58));assert js('metrics[1].v')==58
        click('#list');click('#apps');assert js("!!document.querySelector('#usage')")
        pulse(dict(example,access='on',apps=[['<img onerror=oops>','studio.test',4200000],['WolfGrid','studio.wolf.wolfgrid2',215000]]))
        assert js("document.querySelectorAll('.row').length===2 && !document.querySelector('.row img')")
        click('.row');assert js("panel==='detail' && appMode && focus===0")
        click('#backList');click('#map');assert js("appMode && !panel")
        click('.cell');assert js("panel==='detail' && !appMode && focus===0")
        click('#close');click('#list');click('#sys')
        assert js("document.querySelectorAll('.row').length") == 6
        click('#close')
        for i in range(64):pulse(dict(example,rx=i*12354))
        assert js('hist[3].length')==60
        pulse({});assert js('metrics.every(m=>m.value==="—")')
        assert not errors,errors
        print(w,h,'passed',flush=True)
        t.close()
    b.close()
