"""Two touch screens and a disposable local server. No provider or credentials needed."""
import os
from playwright.sync_api import sync_playwright


with sync_playwright() as p:
    browser = p.chromium.launch(executable_path=os.getenv("CHROME_BIN"))
    lead, guest = [browser.new_page(viewport={"width":360,"height":780},is_mobile=True,
                                    has_touch=True) for _ in range(2)]
    errors = []
    for page in (lead, guest):
        page.set_default_timeout(10000)
        page.on("pageerror",lambda e: errors.append(str(e)))
        page.goto("http://127.0.0.1:8787")
        page.locator('[data-op="register"]').tap()
        page.locator("#hero").wait_for()

    def tap(op, page=lead):
        if op in ("tab:party","tab:talk","tab:pack","tab:realm"):
            page.locator('.dock [data-op="tab:menu"]').tap()
        page.locator(f'button[data-op="{op}"]:visible').first.tap()

    def turn(n):
        for page in (lead, guest):
            page.locator(".mast small").filter(has_text=f"Turn {n}").wait_for()
            assert page.evaluate("document.body.scrollWidth<=innerWidth")

    tap("create")
    tap("tab:party")
    tap("invite")
    guest.fill("#invite",lead.locator("#code input").input_value())
    tap("join",guest)
    turn(1)
    tap("tab:field")
    tap("resident")
    lead.wait_for_function("""() => getComputedStyle(document.querySelector("#resident .closeup>div")).backgroundImage.includes("portraits.webp")""")
    tap("topic:memory")
    assert "bowl" in lead.locator(".answer").inner_text()
    tap("topic:work")
    assert lead.evaluate("state.routine.task") in lead.locator(".answer").inner_text()
    tap("dismiss")
    tap("tab:pack")
    tap("move:story_blade")
    turn(2)
    assert "Equipped" in lead.locator(".kit.here").inner_text()
    tap("tab:field")
    tap("move:story_explore")
    turn(3)
    lead.wait_for_function("() => !busy")
    # Preview the step from 22 to 17. Release commits one shared move.
    plot=lead.locator(".plot")
    lead.wait_for_timeout(400)
    bounds=plot.bounding_box()
    touch=lead.context.new_cdp_session(lead)
    def finger(event,x=0,y=0):
        point={"x":bounds["x"]+x*bounds["width"]/600,"y":bounds["y"]+y*bounds["height"]/500}
        touch.send("Input.dispatchTouchEvent",{"type":event,"touchPoints":[] if event=="touchEnd" else [point]})
    finger("touchStart",186,382)
    finger("touchMove",218,365)
    finger("touchMove",243,352)
    lead.wait_for_function('() => document.querySelector(".walkLine").getAttribute("points")')
    turn(3)
    finger("touchEnd")
    turn(4)
    assert guest.evaluate("state.chapter.trail.at")==17
    for n,action in [(6,"enter"),(9,"salvage")]:
        tap("move:story_survey")
        turn(n-1)
        assert lead.evaluate("state.chapter.trail")==guest.evaluate("state.chapter.trail")
        assert guest.locator(".plot button").count()==0
        tap("interact:site")
        turn(n-1)
        tap("commit:"+lead.evaluate("tileKey(state.chapter.trail.board.target)"))
        turn(n)
        tap("commit:story_"+action)
        turn(n+1)
    assert guest.evaluate("state.chapter.tonics")==2
    tap("move:story_backtrack")
    turn(11)
    for page in (lead,guest):
        page.locator(".pursuitNote").wait_for()
        assert page.evaluate("state.chapter.trail.pursuit.distance>1")
    tap("move:story_backtrack")
    turn(12)
    def move(key,actor=lead):
        n=lead.evaluate("state.version")
        actor.wait_for_function("() => !busy")
        tap("move:story_"+key,actor)
        turn(n+1)

    def cross():
        if lead.evaluate("Boolean(state.chapter.options.story_survey)"):
            move("survey")
        move(lead.evaluate("tileKey(state.chapter.trail.board.target).slice(6)"))

    # Follow Iona's dialogue through recruitment without visiting another panel.
    if lead.locator(".lens.tracking").count():
        tap("camera")
    canvas=lead.locator(".plate canvas")
    box=canvas.bounding_box()
    canvas.tap(position={"x":box["width"]*358/530,"y":box["height"]*398/662})
    turn(12)
    for n,key in enumerate(("ferry","listen","promise"),13):
        tap("commit:story_"+key)
        turn(n)
    assert lead.evaluate("state.chapter.joined")
    lead.locator('#interaction [data-op="dismiss"]').tap()
    move("explore")
    cross()
    move("enter")
    cross()
    for depth in (1,2):
        move("deeper")
        cross()
        move("challenge")
        move("screen" if depth==1 else "flank",guest)
        for _ in range(6):
            n=lead.evaluate("state.version")
            tap("interact:enemy")
            tap("commit:story_shoot")
            turn(n+1)
            for page in (lead,guest):
                assert page.locator(".exchange .hitNumber").count()>=1
            if not lead.evaluate("state.chapter.trail.foe"):
                break
        for page in (lead,guest):
            page.locator(".lootTag").wait_for()
            assert page.evaluate("state.chapter.trail.drop.count")==depth+1
        if depth==1:
            before=lead.evaluate("state.chapter.forge.left")
            tap("interact:loot")
            n=lead.evaluate("state.version")
            tap("commit:story_collect")
            turn(n+1)
            assert guest.evaluate("state.chapter.forge.left")==before+2
            assert guest.locator(".lootTag").count()==0
        if depth==1 and lead.evaluate("state.chapter.hp<10"):
            tap("tab:pack")
            move("tonic")
            tap("tab:field")
    assert guest.evaluate("state.chapter.crowns.length")==1
    tap("tab:pack")
    move("fang")
    tap("tab:field")
    for _ in range(4):
        move("backtrack")
    assert guest.evaluate("state.chapter.worn")=="fang"
    tap("tab:talk")
    move("pledgemedicine")
    move("deliverjob")
    assert guest.evaluate("state.nearby[0].trust")==1
    tap("tab:pack")
    for k in ("heart","iron","aim","temper","basket","blade"):
        move(k)
    assert guest.evaluate("state.chapter.forge.rank")=="Epic"
    assert guest.evaluate("state.chapter.learned.length")==3
    tap("tab:field")
    tap("roads")
    route=lead.evaluate("Object.entries(state.wildways)[0]")
    move(route[0][6:])
    cross()
    move("gather")
    move("cross")
    assert guest.evaluate("state.camp")==route[1]["dest"]
    # Work from an adjacent free tile. Both clients should see the same new passage.
    move("explore")
    move("survey")
    key=lead.evaluate("""() => {
      const t=state.chapter.trail;
      return Object.keys(state.chapter.options).find(k=>k.startsWith('story_tile')&&
        Object.keys(t.board.blocked).some(b=>{
          const a=k.charCodeAt(k.length-1)-97;
          return Math.abs(a%5-b%5)+Math.abs(Math.floor(a/5)-Math.floor(b/5))===1;
        })).slice(6);
    }""")
    move(key)
    op=lead.evaluate("Object.keys(state.chapter.options).find(k=>k.startsWith('story_clear'))")
    lead.locator(".prose details summary").first.tap()
    lead.locator('.prose [data-op="interact:'+op[6:]+'"]').tap()
    n=lead.evaluate("state.version")
    tap("commit:"+op)
    turn(n+1)
    for page in (lead,guest):
        assert page.evaluate("state.chapter.trail.board.works")==ord(op[-1])-97
    assert not errors, errors
    print("Two players cleared the vault, fulfilled a request, trained, forged and crossed the wilds.")
    browser.close()
