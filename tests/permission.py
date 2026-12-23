"""Exercise the actual optional nativeMessaging grant on a separate Windows desktop.
Run with pywin32, Playwright and Chromium. No user browser profile is opened.
"""
from pathlib import Path
import ctypes, subprocess, sys, os, uuid
from ctypes import wintypes as w
import win32process as proc, win32event, win32con
from playwright.sync_api import sync_playwright

usr=ctypes.WinDLL("user32")
def isolated():
    usr.CreateDesktopW.argtypes=[w.LPWSTR,w.LPWSTR,w.LPVOID,w.DWORD,w.DWORD,w.LPVOID]
    usr.CreateDesktopW.restype=w.HANDLE
    usr.CloseDesktop.argtypes=[w.HANDLE]
    name='Shiling_Test_'+uuid.uuid4().hex
    desktop=usr.CreateDesktopW(name,None,None,0,0x10000000,None)
    assert desktop,ctypes.get_last_error()
    boot=proc.STARTUPINFO()
    boot.lpDesktop=name
    env=dict(os.environ)
    out=Path.cwd()/'tmp'/(name+'.log')
    env.update(SHILING_TEST_DESKTOP=name,SHILING_TEST_LOG=str(out))
    try:
        cmd=subprocess.list2cmdline([sys.executable,'-u',__file__,'--child',*sys.argv[1:]])
        p,t,pid,tid=proc.CreateProcess(sys.executable,cmd,None,None,False,win32con.CREATE_NO_WINDOW,env,str(Path.cwd()),boot)
        t.Close()
        if win32event.WaitForSingleObject(p,115000)!=0:raise RuntimeError("first-grant test timed out")
        return proc.GetExitCodeProcess(p)
    finally:
        usr.CloseDesktop(desktop)
        if out.exists():print(out.read_text('utf8'))
if '--child' not in sys.argv:sys.exit(isolated())
sys.stdout=sys.stderr=open(os.environ['SHILING_TEST_LOG'],'w',encoding='utf8',buffering=1)
usr.GetThreadDesktop.restype=w.HANDLE
usr.GetUserObjectInformationW.argtypes=[w.HANDLE,w.UINT,w.LPVOID,w.DWORD,w.LPDWORD]
desk=usr.GetThreadDesktop(ctypes.windll.kernel32.GetCurrentThreadId())
buf=ctypes.create_unicode_buffer(100)
count=w.DWORD()
assert usr.GetUserObjectInformationW(desk,2,buf,ctypes.sizeof(buf),ctypes.byref(count))
assert buf.value==os.environ['SHILING_TEST_DESKTOP'] and buf.value.startswith("Shiling_Test_")
sys.argv[1:]=[sys.argv[2] if len(sys.argv)>2 else "build/desktop/preview/网页扩展","--fixture-grants","--fixture-link","--first-grant"]
import web
profile=web.root/'profile'
profile.mkdir()
(profile/'shiling-qa').touch()
os.environ["SHILING_TEST_PROFILE"]=str(profile)

def test():
    with sync_playwright() as pw:
        ctx=pw.chromium.launch_persistent_context(str(profile),channel="chromium",headless=False,locale="zh-CN",
            viewport={'width':960,'height':690},args=["--disable-extensions-except="+str(web.extension),
            "--load-extension="+str(web.extension),"--disable-background-networking","--force-renderer-accessibility","--no-first-run"])
        ctx.set_default_timeout(7600)
        def route(r):
            if r.request.url=="https://chat.deepseek.com/":
                r.fulfill(status=200,content_type='text/html; charset=utf-8',body=web.fixture(web.domains[-1]),
                    headers={"Content-Security-Policy":"frame-src 'self'; object-src 'none'"})
            else:r.abort()
        ctx.route("https://**/*",route)
        try:
            worker=ctx.service_workers[0] if ctx.service_workers else ctx.wait_for_event('serviceworker')
            cid=worker.url.split('/')[2]
            url=f'chrome-extension://{cid}/popup.html'
            host=web.connected_host(cid)
            assert 'nativeMessaging' not in worker.evaluate("chrome.permissions.getAll()")['permissions']
            site=ctx.new_page()
            site.on('console',lambda msg:print("site",msg.text[:180]) if msg.type=="error" else None)
            worker.evaluate("""() => {globalThis.sent=[];chrome.runtime.onMessage.addListener((m,s)=>{if(m?.type==='garden'&&s.origin==='https://chat.deepseek.com')sent.push(s.tab.active?m.action:'inactive')})}""")
            site.goto("https://chat.deepseek.com/")
            site.wait_for_selector('[data-shiling]')
            site.locator("#chat-input").fill("留在原处的未发消息")
            def popup():
                tab=ctx.new_page()
                tab.goto(url)
                tab.wait_for_selector('#name:not(:empty)')
                tab.locator('[data-tab=life]').click()
                return tab
            def pair(tab):
                assert tab.locator('#link').inner_text()=='连接'
                tab.locator('#link').click()
                tab.wait_for_timeout(1000)
                if 'nativeMessaging' not in tab.evaluate("chrome.permissions.getAll()")['permissions']:
                    subprocess.run(["pwsh.exe","-NoProfile","-File",str(Path(__file__).with_name('allow-local.ps1'))],
                        creationflags=subprocess.CREATE_NO_WINDOW,timeout=18,check=True,stdout=sys.stdout,stderr=sys.stderr)
                tab.locator('#link',has_text='断开').wait_for()
                print("Optional grant",tab.locator("#linkLabel").text_content())
                assert tab.evaluate("async()=>!!(await chrome.storage.local.get('sharedPlot')).sharedPlot")
                assert tab.input_value('#crop')=='小萝卜'
                tab.locator('[data-tab=buddy]').click()
                tab.locator('#useStyle').click()
                tab.locator('#buddyHelp',has_text="已套用").wait_for()
                assert tab.input_value('#petSize')=='248' and tab.input_value('#petFont')=='20'
                tab.locator('[data-tab=life]').click()
                tab.locator('#prop').select_option(index=3)
                tab.wait_for_timeout(700)
                assert "prop=3" in host.read_text("utf8")
            tab=popup()
            pair(tab)
            tab.locator('#pasture').check()
            tab.locator('[data-tab=buddy]').click()
            tab.locator('#petOn').check()
            tab.wait_for_timeout(900)
            host.write_text(host.read_text("utf8").replace("prop=3","prop=1"),"utf8")
            assert 'prop=1' in host.read_text('utf8')
            tab.close()
            site.bring_to_front()
            # Playwright emulates focus even on inactive tabs. Issue a focus
            # event after bringing the real, authorized fixture to the front.
            site.wait_for_timeout(500)
            site.evaluate("window.dispatchEvent(new Event('focus'))")
            site.wait_for_timeout(1500)
            assert worker.evaluate("sent.includes('read')")
            assert worker.evaluate("async()=> (await chrome.storage.local.get('sharedPlot')).sharedPlot.prop")==1
            assert site.locator('[data-shiling]').count()==1
            assert len(site.frames)==1
            b=site.locator(".box").bounding_box()
            x=round(b["x"]+b["width"]*.19)
            y=round(b["y"]-45)
            assert site.evaluate("xy=>document.elementFromPoint(...xy)?.hasAttribute('data-shiling')",[x,y])
            site.mouse.dblclick(x,y)
            site.wait_for_timeout(1200)
            assert worker.evaluate("sent.filter(v=>v==='chat').length")==1
            assert len(site.frames)==1
            print("Site focus read, single double-click chat command and frame cleanup OK")
            assert site.locator("#chat-input").input_value()=="留在原处的未发消息"
            tab=popup()
            tab.locator('#link',has_text="断开").wait_for()
            tab.locator('#linkLabel',has_text="已共享桌面牧场").wait_for()
            tab.wait_for_timeout(400)
            assert len(site.frames)==1
            tab.locator('#link').click()
            tab.locator('#link',has_text='连接').wait_for()
            assert 'nativeMessaging' not in tab.evaluate("chrome.permissions.getAll()")['permissions']
            pair(tab)
            tab.close()
            site.wait_for_timeout(5400)
            assert site.locator('[data-shiling]').count()==1
            assert site.locator("#chat-input").input_value()=="留在原处的未发消息"
            print("Grant, style, real native write, closed popup, reopen, revoke, grant again and live tab OK.")
        finally:ctx.close()
try:test()
finally:web.unregister_test_host()
