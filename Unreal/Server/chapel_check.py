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
    for n,key in enumerate(["chapel","readbook","sun","reed","moon","search","descend","chest"],2):
        tap("move:story_"+key)
        turn(n)
        if key=="readbook":
            lead.locator(".room canvas").tap(position={"x":116,"y":280})
            lead.keyboard.press("ArrowLeft")
            turn(n)
        if key=="sun":
            assert "sun" in guest.locator(".pattern").text_content()
        if key=="reed":
            lead.reload()
            lead.locator('[data-op^="open:"]').first.tap()
            lead.locator(".pattern").wait_for()
            assert "reed" in lead.locator(".pattern").text_content()
    tap("move:story_bracegate",guest)
    turn(10)
    tap("inspect")
    tap("move:story_winch")
    turn(11)
    assert "without injury" in lead.locator(".episode").inner_text()
    tap("move:story_arrest")
    turn(12)
    assert "All twelve come home" in guest.locator(".episode").text_content()
    assert not errors,errors
    print("Both players reached the landing, secured the winch and completed the crossing.")
    browser.close()
