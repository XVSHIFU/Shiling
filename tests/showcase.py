"""Check the portable scene sampler. The optional clip is captured from the actual web renderer."""
from datetime import datetime, timezone
from pathlib import Path
import subprocess
import sys
from playwright.sync_api import sync_playwright

base=Path(__file__).resolve().parents[1]
out=base/"artifacts"
file=out/"时令-窗沿小剧场.html"
record="--record" in sys.argv
assert file.exists()
errors=[]
network=[]
with sync_playwright() as pw:
    chromium=pw.chromium.launch(channel="chromium",headless=True)
    page=chromium.new_page(viewport={"width":1012,"height":920},locale="zh-CN",device_scale_factor=1)
    page.set_default_timeout(4000)
    page.on("pageerror",lambda e:errors.append(str(e)))
    page.on("request",lambda r:network.append(r.url) if r.url.startswith(("http:","https:")) else None)
    page.clock.install(time=datetime(2026,12,22,6,tzinfo=timezone.utc))
    page.goto(file.resolve().as_uri())
    page.clock.pause_at(datetime(2026,12,22,6,0,3,tzinfo=timezone.utc))
    def tap(selector):
        page.locator(selector).evaluate("e=>e.click()")
    def field():
        return page.locator("#canvas").evaluate("e=>e.toDataURL()")
    def change(selector,v):
        page.locator(selector).evaluate("(e,v)=>{e.value=v;e.dispatchEvent(new Event('change'))}",str(v))
    def sample(n):
        tap('[data-id="%d"]'%n)
    def go(dt):
        page.clock.run_for(dt)
    for i in range(42):
        change("#all",i)
        assert page.locator("#name").text_content()
        if 29<=i<=40:assert page.locator("#play").is_visible(),i
        assert page.evaluate("""()=>{const e=document.querySelector('#canvas'), c=e.getContext('2d');
         return c.getImageData(0,0,e.width,e.height).data.some((n,i)=>i%4===3&&n>0)&&
          !c.getImageData(26,124,e.width-52,e.height-154).data.some(n=>n>0)}"""),i
    assert page.locator("[data-holiday]").count()==12
    tap("#backdrop")
    assert page.locator("#stage").evaluate("x=>getComputedStyle(x).backgroundImage==='none'")
    for holiday in range(29,41):
        tap('[data-holiday="%d"]'%holiday)
        assert page.locator("#all").input_value()==str(holiday)
        assert page.locator("#holidays [aria-pressed=true]").count()==1
    tap("#backdrop")
    change("#all",30)
    tap("#edges")
    assert not page.locator("#play").is_visible()
    tap("#edges")
    assert page.locator("#play").is_visible()
    sample(27)
    go(70)
    prev=field()
    go(350)
    assert prev!=field()
    tap("#pause")
    still=field()
    go(500)
    assert still==field()
    tap("#play")
    go(400)
    assert still!=field()
    tap("#mode");assert page.locator("html").get_attribute("data-night") is not None
    tap("#visitors")
    go(30)
    page.locator("textarea").fill("离线试写")
    tap("#erase")
    assert page.locator("textarea").input_value()==""
    sample(41)
    change("#crop","小萝卜")
    steps=[]
    for b in page.locator("#phase button").all():
        b.evaluate("e=>e.click()")
        steps.append(field())
    assert len(set(steps))==4
    tap("#feed")
    go(700)
    assert steps[-1]!=field()
    for width in (320,375,480,640,766,845,924,1360):
        page.set_viewport_size({"width":width,"height":900})
        go(100)
        assert page.evaluate("document.body.scrollWidth")<=width,width
        assert page.locator("nav button").evaluate_all("bs=>bs.every(b=>b.getBoundingClientRect().height>=34)")
        assert page.locator("#holidays button").evaluate_all("bs=>bs.every(b=>b.scrollWidth<=b.clientWidth+1)"),width
    page.emulate_media(reduced_motion="reduce")
    sample(1);go(330)
    static=field()
    go(550)
    assert static==field() and page.locator("#play").is_disabled()
    assert not errors and not network,(errors,network)
    print("Offline sampler OK, including all seasons, plant stages and reduced motion",flush=True)
    if record:
        page.set_viewport_size({"width":1012,"height":882})
        page.emulate_media(reduced_motion="no-preference")
        page.reload()
        go(140)
        page.screenshot(path=out/"时令-小剧场.png",full_page=True)
        box=page.locator("#stage").bounding_box()
        clip={k:int(v) for k,v in box.items()}
        clip.update(width=clip["width"]//2*2,height=clip["height"]//2*2)
        fps=24
        cmd=["ffmpeg","-nostdin","-loglevel","error","-y","-f","image2pipe","-framerate",str(fps),"-vcodec","png","-i","pipe:0",
           "-c:v","libx264","-an","-vf","format=yuv420p","-crf","15","-movflags","+faststart",str(out/"时令-窗沿小剧场.mp4")]
        encoder=subprocess.Popen(cmd,stdin=subprocess.PIPE,cwd=base)
        try:
            for i in (27,1,25,35,41):
                sample(i)
                go(50)
                if i==41:tap("#feed")
                previous=0
                n=fps*(6 if i==41 else 5)
                for j in range(n):
                    stamp=round(j*1000/fps)
                    if stamp>previous:go(stamp-previous)
                    previous=stamp
                    assert not errors,errors
                    encoder.stdin.write(page.screenshot(clip=clip))
                print("recorded",i,n,"frames",flush=True)
        finally:
            encoder.stdin.close()
            assert encoder.wait(timeout=60)==0
    chromium.close()
