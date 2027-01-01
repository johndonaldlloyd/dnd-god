# The bell keeper’s crossing

This optional extension uses the existing story move transaction, turn lock, guest permissions and checkpoint restore. No native save changes. Existing chapel saves open on the ground floor. The feature keeps the earlier manifest, blessing, companion and road routes available.

Test a new expedition and a legacy save. Read the lectern, ring the bells, check that incorrect guesses have a visible consequence and explore the landing below. Restore a checkpoint and verify that changing the fate of the boat changes the outcome.

[Chapel on a phone](playtest/chapel.jpg) · [Hidden landing on a phone](playtest/landing.jpg)

## Rules

- The clue depends on the region. Three pulls form one attempt. A wrong sequence alerts the collector, adding 2 HP to each bridge fight. This penalty never stacks.
- The overworld clock for Rising water advances on travel between named sites. Inspecting a room or using the stairs does not count as a journey.
- The guest can secure the ratchet once. Iona can help a solo hero. The solo force option previews the injury and cannot reduce the hero below 1 HP.
- Taking the boat ends this story. Read the choices before committing. The regional map remains available afterward.

## Checks

Run python chapel_check.py with Playwright and CHROME_BIN against a disposable server. The two mobile contexts use a one-use invitation, check that the bell sequence survives refreshing the lead's tab, and exercise the guest action. Run python phone_check.py to verify earlier routes. The screenshots above are Chromium captures with fictional data.
