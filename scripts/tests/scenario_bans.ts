// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a scenario may ban, in the two campaign parks that between them ban all four. A National Treasure forbids
// landscaping and removing trees: its landscaping button opens no menu, and the delete tool leaves a tree in
// place and says so. Goldrush! forbids marketing and high construction: its park window has no campaigns tab, and
// a tree goes on the ground but not raised far above it.
//
//   ./nob script scripts/tests/scenario_bans.ts -- --no-audio

export {};

const kWindow = "PID_Title";

/** Opens the park's window and says whether it has a campaigns tab. */
async function has_campaigns(): Promise<boolean> {
    if (ui.find("tools/Management/Man_Park") === undefined)
        await ui.click(`tools/Management/${must(ui.children("tools/Management"), "tools/Management shown")[0]}`);
    await until(() => ui.find("tools/Management/Man_Park") !== undefined, 120, "the management menu");
    await ui.click("tools/Management/Man_Park");
    await until(() => ui.find(kWindow) !== undefined, 120, "the park's window");
    await frames(10);
    const found = under(kWindow, "ParkInfoDialogIcon_Campaigns") !== undefined;
    await screenshot(found ? "campaigns_tab" : "no_campaigns_tab");
    await ui.click(`${kWindow}/close`);
    await until(() => ui.find(kWindow) === undefined, 60, "the park's window to close");
    return found;
}

/** Opens a campaign park and waits for its build menus. */
async function open(name: string): Promise<void> {
    await park.open(`Campaigns/Base/${name}.dat`);
    await until(
        () => ui.find("tools/Land/Land") !== undefined && build.stalls() !== undefined,
        1200,
        "the build lists",
    );
    await frames(10);
}

/** Takes a tree from the lists and moves the pointer until it fits ground at least `low` up; gives where that is in the window. */
async function hold_tree(low = -Infinity): Promise<{ x: number; y: number }> {
    expect(build.pick("Style/Vanilla/Style", "Pine_Snow01"), "a tree in the scenery lists");
    await frames(2);
    const { width, height } = map.size();
    for (let row = 0; row < height; row += 2)
        for (let col = 0; col < width; col += 2) {
            const tile = map.tile(col, row);
            if (!tile?.owned || Math.min(...tile.corners) < low) continue;
            camera.look({ col: col + 0.5, row: row + 0.5 }, { col: col + 0.5, row: row + 4.5, up: 25 });
            await frames(2);
            const at = map.screen(col + 0.5, row + 0.5);
            if (at === undefined) continue;
            pointer.move(at.x, at.y);
            await frames(2);
            if (build.placing()?.problem === "none") return at;
        }
    throw new Error("no open ground of the park's own");
}

const trees = () => map.objects().filter((o) => o.symbol === "Pine_Snow01").length;

await open("ANationalTreasure");
expect(await has_campaigns(), "a campaigns tab where only landscaping and removing trees are banned");
const land = must(ui.find("tools/Land/Land"), "the landscaping button");
expect(land.disabled === true && !!land.tooltip, "the landscaping button disabled, with a tooltip that says why");
await ui.click("tools/Land/Land").catch(() => undefined);
await frames(5);
expect(ui.find("tools/Land/Land_Brush_Height") === undefined, "no landscaping tools");
await screenshot("no_landscaping");

// A tree can be placed, but not removed again: it stays, and a box says why.
const before = trees();
const planted = await hold_tree();
await pointer.click(planted.x, planted.y);
await frames(3);
build.stop();
expect(trees() === before + 1, `a tree placed (${before} then ${trees()})`);
await ui.click("tools/Delete/Obj_Delete");
await ui.click("tools/Delete/GUI2_DeleteSingleItem");
await frames(2);
await pointer.click(planted.x, planted.y - 0.05);
await until(() => ui.find("prize_won") !== undefined, 60, "a box about the tree");
await screenshot("tree_stays");
expect(trees() === before + 1, "the tree still standing");

await open("Goldrush!");
expect(!(await has_campaigns()), "no campaigns where marketing is banned");
await ui.click("tools/Land/Land");
await frames(5);
expect(
    ui.find("tools/Land/Land_Brush_Height") !== undefined,
    "landscaping tools where only marketing and high construction are banned",
);
await ui.click("tools/Land/Land");

// A tree goes on the ground, but not raised far above it.
const spot = await hold_tree(0);
const ground = build.placing()!.site!.height;
let highest = ground;
pointer.shift(true);
await frames(2);
for (let up = 0; build.placing()?.problem === "none" && up < 0.45; up += 0.01) {
    highest = build.placing()!.site!.height;
    pointer.move(spot.x, spot.y - up);
    await frames(2);
}
log("a tree on ground of", ground, "goes up to", highest);
expect(highest > ground, "the tree raised a little");
expect(build.placing()?.problem === "too high", `the tree refused as too high, not ${build.placing()?.problem}`);
await screenshot("too_high");
pointer.shift(false);
build.stop();
