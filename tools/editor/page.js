"use strict";
// The editor's page: the map of a part with the game's enemies and the player's, and what places, moves and tries them. tools/editor.py serves it, and
// keeps all there is to keep: this only has the list of places, and sends it whole at each change.
const $ = id => document.getElementById(id), COLORS = ["green", "yellow", "blue", "red"], SWATCH = ["#8b9a3e", "#d9a53a", "#4a66a8", "#b83a5c"];
const VIEW_W = 320, VIEW_H = 224, MARGIN = 64, MINE = "#57d9ff", THEIRS = "#ff8f6b", GO = "#58c26a";

let data, level = null, part = null, places = [], here = [], swaps = [], moved = [];  // All the places, those of this part, what the game's own have in place of theirs here, and which of those are somewhere else.
let view = { x: 0, y: 0, zoom: 2 }, armed = null, linking = null, joining = null, chosen = null, theirs = null, drag = null, carried = null, pointer = null;
let lines = [], owns = {}, placing = false, swapping = null, tried = null;  // The fights' lines of this part, the player's own fights by their number, a new one looking for its place, whom one of the player's takes the place of, and the last fight that played itself.
let undo = [], redo = [], saving = null, live = { running: false }, starting = false;
const icons = {}, pictures = {}, kinds = {}, views = {}, flags = {}, faces = [];

// ----- Pictures.
function icon(name) {
  const how = data.icons[name];
  if (!how) return null;
  if (!icons[name]) {
    const image = new Image();
    image.src = `/icon/${name}.png`;
    icons[name] = { image, how, all: how.steps.reduce((a, b) => a + b, 0) };
  }
  return icons[name];
}
// A hidden place's go by its size, and the rest's by the color.
const iconOf = place => kinds[place.kind].own ? icon(kinds[place.kind].icon) : icon(`${kinds[place.kind].type}_${place.size ? kinds[place.kind].sizes.indexOf(place.size) : COLORS.indexOf(place.color)}`);
const theirIcon = one => icon(`${one.type}_${one.color || 0}`) || icon(`${one.type}_0`);
function frameOf(one, moves) {
  if (!moves) return one.how.still;
  let step = Math.floor(performance.now() / 33.3) % one.all, i = 0;
  while (step >= one.how.steps[i]) step -= one.how.steps[i++];
  return i;
}
function drawThing(c, one, x, y, scale, flip, moves) {
  if (!one.image.complete || !one.image.naturalWidth) return;
  const { w, h, x: ox, y: oy } = one.how;
  c.save();
  c.translate(x, y);
  c.scale(flip ? -scale : scale, scale);
  c.drawImage(one.image, frameOf(one, moves) * w, 0, w, h, -ox, -oy, w, h);
  c.restore();
}
// ----- What is in the prisoners, the hidden places and the crates. A number of the game's is an item or, from 34 on, a card, which does nothing in the modes.
const HIDDENWHO = [0x64, 0x66];  // The hidden places with someone in them.
const CARD = 34, itemNamed = name => data.items.find(i => i.name === name), itemNumbered = number => data.items.find(i => i.number === number);
const swapOf = one => swaps.find(s => s.type === one.type && s.x === one.x && s.y === one.y);
const thingsOf = place => place.gives.split(",");  // What one of the player's has, by name: only Rumi and Madoka can have several.
const inside = one => { const swap = swapOf(one); return swap ? itemNamed(swap.gives).number : one.gives; };
// ----- The game's own of the two waters and of the fights, which can be somewhere else or not be there: a "moved" of the places says which, by where the game has it, and in a fight
// also by its wave and which of it, as two of them can come from one place.
const GONE = "gone", sameOne = (m, one) => m.type === one.type && m.x === one.x && m.y === one.y && (m.fight || 0) === (one.nth ? one.fight : 0) && (!one.nth || (m.wave === one.wave && m.nth === one.nth));
const moveOf = one => moved.find(m => sameOne(m, one)), isGone = one => { const move = moveOf(one); return !!move && move.to === GONE; };
function spotOf(one) {
  const move = moveOf(one);
  if (!move || move.to === GONE) return one;
  const [x, y] = move.to.split(":").map(Number);
  return { x, y };
}
// Where it goes: a place, GONE, or null for where the game has it. It only changes the list: change() or a drag remembers and saves it.
function putTheirs(one, to) {
  const move = moveOf(one), next = to === GONE ? GONE : to && (to.x !== one.x || to.y !== one.y) ? `${to.x}:${to.y}` : null;
  if (move) places.splice(places.indexOf(move), 1);
  if (next) places.push({ mission: part.mission, part: part.part, x: one.x, y: one.y, kind: "moved", type: one.type, to: next, ...(one.nth ? { fight: one.fight, wave: one.wave, nth: one.nth } : {}) });
  ofPart();
}
const kindOfTheirs = one => data.kinds.find(k => k.type === one.type) || data.kinds.find(k => k.en === one.en);
// One of a fight keeps the height it has unless there is a floor right there, as many come down from over the picture.
function settleTheirs(one, x, y, free) {
  if (!one.nth) return settle(kindOfTheirs(one).name, x, y, free);
  const at = { x: Math.round(x), y: Math.round(y) }, floor = free ? null : floorAt(at.x, at.y);
  return floor !== null && Math.abs(floor - at.y) <= 12 ? { x: at.x, y: floor } : at;
}
const AMOUNTS = [1, 2, 3, 4, 5, 6, 8], manyIn = one => { const swap = swapOf(one); return (swap && swap.amount) || one.many || 1; };
function itemTitle(number) {
  const item = itemNumbered(number);
  return item ? item[LANG] : number >= CARD && data.cards[number - CARD] ? T.card(data.cards[number - CARD]) : T.other;
}
// What one has, over it: a small sign with its picture, or an empty one for a card. With several, up to four of them side by side.
function drawInside(numbers, x, y, back, ratio, shown, many = 1) {
  const shows = [].concat(numbers).slice(0, 4), side = 24 * ratio, top = y - side - 5 * ratio, wide = side + (shows.length - 1) * 21 * ratio;
  ctx.fillStyle = back; ctx.beginPath(); ctx.roundRect(x - wide / 2, top, wide, side, 5 * ratio); ctx.fill();
  ctx.beginPath(); ctx.moveTo(x - 5 * ratio, top + side - 1); ctx.lineTo(x + 5 * ratio, top + side - 1); ctx.lineTo(x, y); ctx.fill();
  shows.forEach((number, i) => {
    const one = icon(`i${number}`), middle = x - (wide - side) / 2 + i * 21 * ratio;
    if (one) {
      const { x: ox, y: oy, face: [l, t, r, b] } = one.how, scale = Math.min(20 * ratio / (r - l), 20 * ratio / (b - t));
      drawThing(ctx, one, middle + (ox - (l + r) / 2) * scale, top + side / 2 + (oy - (t + b) / 2) * scale, scale, false, false);
    } else {
      ctx.strokeStyle = shown ? "#fff" : "#8fa0ac"; ctx.lineWidth = 1.5 * ratio; ctx.setLineDash([3 * ratio, 2 * ratio]);
      ctx.strokeRect(middle - 5 * ratio, top + 5 * ratio, 10 * ratio, 14 * ratio); ctx.setLineDash([]);
    }
  });
  if (many > 1) tag(`×${many}`, x + wide / 2 + 12 * ratio, top + side / 2 + 7 * ratio, back, back === MINE ? "#04222c" : "#fff", ratio);
}

// The box of a thing around its feet, with Y down.
function boxOf(one, flip) {
  if (!one) return { l: -8, r: 8, t: -16, b: 0 };
  const { w, h, x, y } = one.how;
  return flip ? { l: x - w, r: x, t: -y, b: h - y } : { l: -x, r: w - x, t: -y, b: h - y };
}

// ----- Places. In the level, x goes right and y up from its bottom; on the canvas, pixels.
const canvas = $("canvas"), ctx = canvas.getContext("2d"), small = $("small"), sctx = small.getContext("2d");
const toX = x => (x - view.x) * view.zoom, toY = y => (level.height - y - view.y) * view.zoom;
const fromX = x => x / view.zoom + view.x, fromY = y => level.height - (y / view.zoom + view.y);
// The highest floor of a column that is not over the place, or just a little, and with none under it the first one over it.
function floorAt(x, y) {
  const list = level.floors[Math.max(0, Math.min(level.floors.length - 1, Math.floor(x / 8)))] || [], along = (((x % 8) + 8) % 8) / 8;
  const tops = list.map(([a, b]) => Math.round(a + (b - a) * along)), under = tops.filter(top => top <= y + 18);
  return under.length ? Math.max(...under) : tops.length ? Math.min(...tops) : null;
}
function settle(kind, x, y, free) {
  x = Math.round(Math.max(0, Math.min(level.width - 1, x)));
  y = Math.round(Math.max(0, Math.min(level.height + 60, y)));
  if (free || kinds[kind].flies || kind === "diver") return { x, y };
  const floor = floorAt(x, y);
  return { x, y: floor === null ? y : floor };
}
const partKey = () => `${part.mission}:${part.part}`;
// Where a test starts: a flag for each part, at first where one comes in.
function flagNow() {
  if (!flags[partKey()]) {
    flags[partKey()] = settle("soldier", ...level.start);
  }
  return flags[partKey()];
}

// ----- Changes: each one can be undone, and is saved at once.
function change(what) {
  remember(JSON.stringify(places));
  what();
  changed();
}
function remember(before) {
  undo.push(before);
  if (undo.length > 200) undo.shift();
  redo = [];
}
function ofPart() {
  const all = places.filter(p => p.mission === part.mission && p.part === part.part);
  here = all.filter(p => !["contents", "moved", "fight"].includes(p.kind));
  lines = all.filter(p => p.kind === "fight");
  const kept = owns;
  owns = {};
  for (const line of lines) if (line.number >= data.own.first) owns[line.number] = Object.assign(kept[line.number] || {}, { what: "lock", own: true, fight: line.number, line, waves: 0 });
  if (theirs && theirs.own && owns[theirs.fight] !== theirs) theirs = null;
  moved = all.filter(p => p.kind === "moved");
  swaps = all.filter(p => p.kind === "contents");
}
function changed() {
  ofPart();
  if (chosen && !here.includes(chosen)) chosen = null;
  if (tried && !["starting", "running"].includes(tried.state)) tried = null;  // What it said was of what there was before.
  showParts(); showSide(); showButtons(); showHint();
  clearTimeout(saving);
  saving = setTimeout(save, 150);
}
async function save() {
  try { await ask("/save", { places }); } catch (error) { say(T.failed + error.message, true); }
}
function turnBack(from, to) {
  if (!from.length) return;
  to.push(JSON.stringify(places));
  const at = chosen ? places.indexOf(chosen) : -1;
  places = JSON.parse(from.pop());
  chosen = places[at] || null;
  changed();
}
async function ask(path, body) {
  let reply;
  try {
    reply = await fetch(path, body === undefined ? {} : { method: "POST", headers: { "Content-Type": "application/json", "X-Editor": "1" }, body: JSON.stringify(body) });
  } catch { throw new Error(T.lost); }
  const found = await reply.json();
  if (found.error) throw new Error(found.error);
  return found;
}
let sayTimer;
function say(text, bad) {
  const box = $("say");
  box.textContent = text;
  box.hidden = false;
  box.className = bad ? "bad" : "";
  clearTimeout(sayTimer);
  sayTimer = setTimeout(() => { box.hidden = true; }, bad ? 9000 : 3500);
}
function add(kind, at, more, also = () => {}) {
  const wave = (more && more.fight ? more : joining && joining.fight ? joining : null)?.wave;
  if (wave === 0 && !kinds[kind].gives) return say(T.onlygivers, true);
  if (wave > 0 && kinds[kind].gives) return say(T.nogivers, true);
  if (here.length >= data.most) return say(T.full(data.most), true);
  const place = { mission: part.mission, part: part.part, kind, color: "green", look: "left", start: "stand", from: "place", times: 1, wait: 2, after: 0, fight: 0, wave: 1, crew: "any", door: "shut", ...joining, ...more, ...at, id: 0 };
  if (kinds[kind].gives) {
    for (const [name, usual] of [["gives", kinds[kind].gives], ["size", kinds[kind].sizes.length && "medium"], ["tough", kinds[kind].toughs.length && "normal"], ["rope", kinds[kind].ropes.length && "short"]]) if (usual) place[name] ||= usual;
    place.amount ||= kinds[kind].amount;
    Object.assign(place, { after: 0 }, place.fight && place.wave === 0 ? {} : { fight: 0, wave: 1 });
  }
  if (place.fight && stays(place)) place.times = 1;
  change(() => { also(); places.push(place); chosen = place; theirs = null; });
}
function erase(place) {
  change(() => {
    places.splice(places.indexOf(place), 1);
    if (place.id) here.forEach(p => { if (p.after === place.id) p.after = 0; });
  });
}
function takeAway(one) {
  if (isGone(one)) return;
  chosen = null; theirs = one;
  change(() => putTheirs(one, GONE));
}
function twin() {
  const { x, y, ...same } = chosen;
  add(same.kind, settle(same.kind, x + 24, y), same);
}
const nameOf = kind => kinds[kind][LANG];

// ----- The fights of this part: the game's locks of the camera, by their number, from 1.
const fightsHere = () => [...level.originals.filter(one => one.what === "lock" && one.waves), ...Object.values(owns)];
const fightName = number => number >= data.own.first ? T.ownfight(number - data.own.first + 1) : level.originals.filter(one => one.what === "lock").length > 1 ? T.fightof(number) : T.fightname;
const fightShort = number => number >= data.own.first ? T.ownshort(number - data.own.first + 1) : String(number);
const lineOf = one => one.own ? one.line : lines.find(line => line.number === one.fight), wavesOf = one => { const line = lineOf(one); return line ? line.waves : one.waves; };
// Where its camera is held, and all that this port shows from there: the view keeps to the level, as the game's does, so near its ends it is not around the camera.
const cameraOf = one => one.own ? [one.line.x, one.line.y] : one.box;
function seenFrom(cx, cy) {
  const left = level.width > VIEW_W ? Math.max(0, Math.min(level.width - VIEW_W, cx - 40)) : (level.width - VIEW_W) / 2, top = Math.max(VIEW_H, Math.min(level.height + MARGIN, cy + 192));
  return [left, top - VIEW_H, VIEW_W, VIEW_H];
}
// The nearest place that the camera can be at with a soldier in its picture, as camera_near in tools/fights.py.
function cameraNear(x, y) {
  let best = null;
  for (const [[x0, y0, x1, y1], [left, bottom, right, top]] of level.zones) {
    const cx = Math.max(left, Math.min(right, x)), cy = Math.max(bottom, Math.min(top, y)), away = Math.abs(cx - x) + Math.abs(cy - y);
    if (x0 < cx + 240 && x1 > cx && y0 < cy + 160 && y1 > cy && (!best || away < best.away)) best = { x: Math.round(cx), y: Math.round(cy), away };
  }
  return best ? { x: best.x, y: best.y } : { x: Math.round(x), y: Math.round(y) };
}
// For a fight around a place, whose floor is as high in the picture as the game keeps it.
const cameraAround = (x, y) => { const floor = floorAt(x, y); return cameraNear(x - 120, (floor === null ? y : floor) - 40); };
function newFight(x, y) {
  const number = [...Array(data.own.most).keys()].map(i => i + data.own.first).find(one => !owns[one]);
  if (!number) return say(T.fullfights(data.own.most), true);
  change(() => { places.push({ mission: part.mission, part: part.part, ...cameraAround(x, y), kind: "fight", number, waves: 1 }); chosen = null; ofPart(); theirs = owns[number]; });
}
function setWaves(one, waves) {
  const line = lineOf(one);
  if (line) line.waves = waves;
  else places.push({ mission: part.mission, part: part.part, x: one.box[0], y: one.box[1], kind: "fight", number: one.fight, waves });
  if (!one.own && waves === one.waves) places.splice(places.indexOf(lineOf(one) || places[places.length - 1]), 1);
}
const inFight = one => here.filter(p => p.fight === one.fight);
function dropWave(one, wave) {
  change(() => {
    places = places.filter(p => !(here.includes(p) && p.fight === one.fight && p.wave === wave));
    inFight(one).forEach(p => { if (p.wave > wave) --p.wave; });
    setWaves(one, wavesOf(one) - 1);
  });
}
// As in the game, or none of it if it is one of the player's.
function clearFight(one) {
  const its = level.originals.filter(o => !one.own && o.what !== "lock" && o.fight === one.fight).map(swapOf);
  change(() => { places = places.filter(p => !(here.includes(p) && p.fight === one.fight) && p !== lineOf(one) && !(moved.includes(p) && p.fight === one.fight) && !its.includes(p)); });
}
const isChanged = one => !!lineOf(one) || inFight(one).length > 0 || moved.some(m => m.fight === one.fight) || level.originals.some(o => o.what !== "lock" && o.fight === one.fight && swapOf(o));
// One that stays where it is put, or is doing something there, cannot come into a view that does not move: it is there from before, so it is one.
const stays = place => !(kinds[place.kind].moves || kinds[place.kind].falls) || place.start !== "stand";
function fightNear(place) {
  const away = one => { const [x, y, w, h] = seenFrom(...cameraOf(one)); return Math.max(x - place.x, place.x - x - w, 0) + Math.max(y - place.y, place.y - y - h, 0); };
  return fightsHere().reduce((a, b) => away(b) < away(a) ? b : a);
}

// ----- Drawing.
function size() {
  for (const one of [canvas, small]) {
    const box = one.getBoundingClientRect(), ratio = devicePixelRatio || 1, w = Math.round(box.width * ratio), h = Math.round(box.height * ratio);
    if (one.width !== w || one.height !== h) { one.width = w; one.height = h; }
  }
}
function picture(layer) {
  if (!pictures[layer.url]) { pictures[layer.url] = new Image(); pictures[layer.url].src = layer.url; }
  const image = pictures[layer.url];
  return image.complete && image.naturalWidth ? image : null;
}
// A far layer is where the game has it for a camera in the middle of what is seen.
function layerStart(layer, middleX, middleY) {
  if (!layer.far) return [layer.left, layer.top];
  const along = (world, own, screen, middle) => {
    const camera = Math.max(0, Math.min(world - screen, middle - screen / 2));
    return world > screen ? camera - camera * (own - screen) / (world - screen) : 0;
  };
  return [layer.left + along(level.width, layer.lw, 240, middleX), layer.top + along(level.height, layer.lh, 160, middleY)];
}
function drawLevel(c, x0, y0, zoom, w, h) {
  const end = Math.min(level.width, x0 + w / zoom), bottom = Math.min(level.height + MARGIN, y0 + h / zoom);
  for (const layer of level.layers) {
    const image = picture(layer);
    if (!image) continue;
    const [left, top] = layerStart(layer, x0 + w / zoom / 2, y0 + h / zoom / 2), repeat = layer.far ? layer.lw : 0;
    let x = repeat ? left - Math.ceil((left - Math.max(0, x0)) / repeat) * repeat : left;
    do {
      c.drawImage(image, (x - x0) * zoom, (top - y0) * zoom, image.width * zoom, image.height * zoom);
      // What is seen here can be taller than the game's view, and go past a far layer: its last rows go on, up and down.
      const first = top + MARGIN, last = first + layer.lh;
      if (repeat && last < bottom) c.drawImage(image, 0, MARGIN + layer.lh - 1, image.width, 1, (x - x0) * zoom, (last - y0) * zoom - 1, image.width * zoom, (bottom - last) * zoom + 1);
      if (repeat && first > y0) c.drawImage(image, 0, MARGIN, image.width, 1, (x - x0) * zoom, 0, image.width * zoom, (first - y0) * zoom + 1);
      x += repeat;
    } while (repeat && x < end);
  }
}
function tag(text, x, y, back, ink, ratio) {
  ctx.font = `700 ${12 * ratio}px "Segoe UI", sans-serif`;
  const w = ctx.measureText(text).width + 10 * ratio;
  ctx.fillStyle = back; ctx.beginPath(); ctx.roundRect(x - w / 2, y - 17 * ratio, w, 17 * ratio, 4 * ratio); ctx.fill();
  ctx.fillStyle = ink; ctx.textAlign = "center"; ctx.textBaseline = "middle"; ctx.fillText(text, x, y - 8 * ratio);
  return { x: x - w / 2, y: y - 17 * ratio, w, h: 17 * ratio };
}
function circle(c, x, y, r, color) { c.fillStyle = color; c.beginPath(); c.arc(x, y, r, 0, 7); c.fill(); }
function outline(one, place, flip, color, ratio) {
  const b = boxOf(one, flip), z = view.zoom;
  ctx.strokeStyle = color; ctx.lineWidth = 2 * ratio; ctx.beginPath();
  ctx.roundRect(toX(place.x) + b.l * z - 4, toY(place.y) + b.t * z - 4, (b.r - b.l) * z + 8, (b.b - b.t) * z + 10 * ratio, 8); ctx.stroke();
}
function drawFight(one, ratio) {
  const color = one.own ? MINE : THEIRS, ink = one.own ? "#04222c" : "#3b1204", [x, y, w, h] = seenFrom(...cameraOf(one)), z = view.zoom;
  const shown = one === theirs || (chosen && chosen.fight === one.fight) || (joining && joining.fight === one.fight);
  ctx.setLineDash([8 * ratio, 6 * ratio]); ctx.strokeStyle = color; ctx.lineWidth = (shown ? 3 : 1.5) * ratio;
  ctx.strokeRect(toX(x), toY(y + h), w * z, h * z); ctx.setLineDash([]);
  one.tag = tag(fightName(one.fight), toX(x + w / 2), toY(y + h) + 18 * ratio, shown ? "#fff" : color, ink, ratio);
}
function drawTheirs(ratio) {
  const z = view.zoom;
  const signs = [];
  for (const one of level.originals) {
    if (one.what === "lock") {
      if ($("showfights").checked && one.box) drawFight(one, ratio);
      continue;
    }
    if (one.what === "enemy" ? !$("showtheirs").checked : !$("showthings").checked) continue;
    const found = theirIcon(one), move = moveOf(one), at = spotOf(one), gone = isGone(one);
    if (move && !gone && (one === theirs || (pointer && pointer.overTheirs === one))) {  // Where the game has it.
      ctx.globalAlpha = .3;
      if (found) drawThing(ctx, found, toX(one.x), toY(one.y), z, false, false);
      ctx.globalAlpha = 1;
      ctx.setLineDash([5 * ratio, 5 * ratio]); ctx.strokeStyle = THEIRS; ctx.lineWidth = 2 * ratio; ctx.beginPath(); ctx.moveTo(toX(one.x), toY(one.y)); ctx.lineTo(toX(at.x), toY(at.y)); ctx.stroke(); ctx.setLineDash([]);
    }
    ctx.globalAlpha = gone ? .25 : one.wave || one.over ? .6 : .9;
    if (found) drawThing(ctx, found, toX(at.x), toY(at.y), z, false, one === theirs && !gone);
    else circle(ctx, toX(at.x), toY(at.y) - 6 * ratio, 5 * ratio, one.what === "way" ? GO : "#cbd5dc");
    ctx.globalAlpha = 1;
    if (gone) {
      const b = boxOf(found, false), mx = toX(at.x) + (b.l + b.r) / 2 * z, my = toY(at.y) + (b.t + b.b) / 2 * z, r = 7 * ratio;
      ctx.strokeStyle = MINE; ctx.lineWidth = 3 * ratio; ctx.beginPath(); ctx.moveTo(mx - r, my - r); ctx.lineTo(mx + r, my + r); ctx.moveTo(mx + r, my - r); ctx.lineTo(mx - r, my + r); ctx.stroke();
    } else if (one.what === "enemy") { ctx.fillStyle = move ? MINE : THEIRS; ctx.fillRect(toX(at.x) - 5 * ratio, toY(at.y) + 2, 10 * ratio, 3 * ratio); }
    if (one.over && one.what === "enemy") tag(T.withover(one.over), toX(one.x), toY(one.y) + boxOf(found).t * z - 6 * ratio, THEIRS, "#3b1204", ratio);
    if (one.gives && !gone) signs.push([one, toX(at.x), toY(at.y) + boxOf(found).t * z]);
    if (one === theirs) outline(found, at, false, THEIRS, ratio);
  }
  if ($("showfights").checked) Object.values(owns).forEach(one => drawFight(one, ratio));
  for (const [one, x, top] of signs) drawInside(inside(one), x, top, swapOf(one) ? MINE : "#22323f", ratio, one === theirs, manyIn(one));
}
function drawMine(ratio) {
  const z = view.zoom;
  for (const place of here) {
    const one = iconOf(place), flip = place.look === "right", x = toX(place.x), y = toY(place.y);
    if (one) drawThing(ctx, one, x, y, z, flip, place === chosen || (pointer && pointer.over === place));
    ctx.fillStyle = MINE; ctx.fillRect(x - 7 * ratio, y + Math.max(0, kinds[place.kind].sizes.length ? boxOf(one).b * z : 0) + 2, 14 * ratio, 4 * ratio);
    if (place.gives) drawInside(thingsOf(place).map(name => itemNamed(name).number), x, y + boxOf(one, flip).t * z, MINE, ratio, false, place.amount);
    const way = place.fight && stays(place) ? "" : place.from === "left" ? "→" : place.from === "right" ? "←" : place.from === "sky" || kinds[place.kind].falls ? "↓" : "";
    const note = [way, place.times === 0 ? "∞" : place.times > 1 ? `×${place.times}` : "", place.fight ? place.wave ? T.waveof(place.wave) : T.theend : ""].filter(Boolean).join(" ");
    if (note) tag(note, x, y + boxOf(one, flip).t * z - (place.gives ? 32 : 6) * ratio, MINE, "#04222c", ratio);
    if (place === chosen) outline(one, place, flip, "#fff", ratio);
  }
  for (const place of here) {  // Who waits for whom.
    const first = place.after && here.find(p => p.id === place.after);
    if (!first) continue;
    const ax = toX(first.x), ay = toY(first.y + 20), bx = toX(place.x), by = toY(place.y + 20);
    ctx.setLineDash([5 * ratio, 5 * ratio]); ctx.strokeStyle = MINE; ctx.lineWidth = 3 * ratio; ctx.beginPath();
    ctx.moveTo(ax, ay); ctx.quadraticCurveTo((ax + bx) / 2, Math.min(ay, by) - 50 * ratio, bx, by); ctx.stroke(); ctx.setLineDash([]);
    circle(ctx, bx, by, 5 * ratio, MINE);
  }
}
function drawFlag(ratio) {
  const at = flagNow(), x = toX(at.x), y = toY(at.y), r = ratio;
  ctx.fillStyle = "#f4efe2"; ctx.fillRect(x - 1.5 * r, y - 44 * r, 3 * r, 44 * r);
  ctx.fillStyle = GO; ctx.beginPath(); ctx.moveTo(x + 1.5 * r, y - 44 * r); ctx.lineTo(x + 27 * r, y - 34 * r); ctx.lineTo(x + 1.5 * r, y - 24 * r); ctx.fill();
  circle(ctx, x, y, 4 * r, GO);
  if (pointer && pointer.overFlag) tag(T.flag, x, y - 48 * r, GO, "#06270e", r);
}
function drawLive(ratio) {
  const [cx, cy] = live.camera, [x, y] = live.player, z = view.zoom;
  ctx.strokeStyle = GO; ctx.lineWidth = 2 * ratio;
  const [left, bottom, w, h] = seenFrom(cx, cy);
  ctx.strokeRect(toX(left), toY(bottom + h), w * z, h * z);
  for (const [, ex, ey] of live.enemies || []) circle(ctx, toX(ex), toY(ey + 18), 5 * ratio, "#ff6b5e");
  circle(ctx, toX(x), toY(y + 18), 9 * ratio, "#fff");
  circle(ctx, toX(x), toY(y + 18), 7 * ratio, GO);
}
function paint() {
  requestAnimationFrame(paint);
  if (!level) return;
  size();
  const ratio = devicePixelRatio || 1, w = canvas.width, h = canvas.height, z = view.zoom, side = Math.min(0, level.side);
  ctx.setTransform(1, 0, 0, 1, 0, 0);
  ctx.imageSmoothingEnabled = false;
  ctx.fillStyle = "#0d151c"; ctx.fillRect(0, 0, w, h);
  ctx.save();
  ctx.beginPath(); ctx.rect(toX(side), toY(level.height + MARGIN), (level.width - 2 * side) * z, (level.height + 2 * MARGIN) * z); ctx.clip();
  ctx.fillStyle = "#1b2833"; ctx.fillRect(0, 0, w, h);
  drawLevel(ctx, view.x, view.y, z, w, h);
  ctx.restore();
  if ($("showfloors").checked) {
    ctx.strokeStyle = "#ffc83d"; ctx.lineWidth = Math.max(1.5 * ratio, z * .6); ctx.beginPath();
    level.floors.forEach((list, i) => list.forEach(([a, b]) => { ctx.moveTo(toX(i * 8), toY(a)); ctx.lineTo(toX(i * 8 + 8), toY(b)); }));
    ctx.stroke();
  }
  drawTheirs(ratio);
  drawMine(ratio);
  drawFlag(ratio);
  if (armed && pointer && pointer.inside) {
    const at = settle(armed, fromX(pointer.x), fromY(pointer.y), pointer.free), one = icon(kinds[armed].own ? kinds[armed].icon : `${kinds[armed].type}_${kinds[armed].sizes.length ? 1 : 0}`);
    ctx.globalAlpha = .75;
    if (one) drawThing(ctx, one, toX(at.x), toY(at.y), z, false, true);
    ctx.globalAlpha = 1;
    ctx.fillStyle = "#ffc83d"; ctx.fillRect(toX(at.x) - 9 * ratio, toY(at.y) + 2, 18 * ratio, 4 * ratio);
  }
  if (placing && pointer && pointer.inside) {
    const at = cameraAround(fromX(pointer.x), fromY(pointer.y)), [x, y, wide, tall] = seenFrom(at.x, at.y);
    ctx.globalAlpha = .18; ctx.fillStyle = MINE; ctx.fillRect(toX(x), toY(y + tall), wide * z, tall * z); ctx.globalAlpha = 1;
    ctx.strokeStyle = MINE; ctx.lineWidth = 3 * ratio; ctx.strokeRect(toX(x), toY(y + tall), wide * z, tall * z);
  }
  if (live.running && live.playing && live.mission === part.mission && live.part === part.part) drawLive(ratio);
  paintSmall(ratio);
}
let smallScale = 1, smallX = 0, smallY = 0;
function paintSmall(ratio) {
  const w = small.width, h = small.height, pad = 8 * ratio;
  sctx.setTransform(1, 0, 0, 1, 0, 0);
  sctx.fillStyle = "#16222d"; sctx.fillRect(0, 0, w, h);
  smallScale = Math.min((w - 2 * pad) / level.width, (h - 2 * pad) / level.height);
  smallX = (w - level.width * smallScale) / 2;
  smallY = (h - level.height * smallScale) / 2;
  sctx.save();
  sctx.translate(smallX, smallY);
  sctx.beginPath(); sctx.rect(0, 0, level.width * smallScale, level.height * smallScale); sctx.clip();
  sctx.imageSmoothingEnabled = true; sctx.globalAlpha = .65;
  drawLevel(sctx, 0, 0, smallScale, level.width * smallScale, level.height * smallScale);
  sctx.globalAlpha = 1;
  const dot = (p, r, color) => circle(sctx, p.x * smallScale, (level.height - p.y - 12) * smallScale, r * ratio, color);
  if ($("showtheirs").checked) level.originals.forEach(o => o.what === "enemy" && !isGone(o) && dot(spotOf(o), 2.5, THEIRS));
  here.forEach(p => dot(p, 4, MINE));
  dot(flagNow(), 4, GO);
  sctx.restore();
  const x0 = Math.max(0, view.x), y0 = Math.max(0, view.y), x1 = Math.min(level.width, view.x + canvas.width / view.zoom), y1 = Math.min(level.height, view.y + canvas.height / view.zoom);
  sctx.strokeStyle = "#fff"; sctx.lineWidth = 1.5 * ratio;
  if (x1 > x0 && y1 > y0) sctx.strokeRect(smallX + x0 * smallScale, smallY + y0 * smallScale, (x1 - x0) * smallScale, (y1 - y0) * smallScale);
}

// ----- The view.
function hold() {
  const w = canvas.width / view.zoom, h = canvas.height / view.zoom, pad = 60;
  view.x = w > level.width + 2 * pad ? (level.width - w) / 2 : Math.max(-pad, Math.min(level.width + pad - w, view.x));
  view.y = h > level.height + 2 * pad ? (level.height - h) / 2 : Math.max(-pad, Math.min(level.height + pad - h, view.y));
}
function zoomTo(zoom, x = canvas.width / 2, y = canvas.height / 2) {
  const wx = x / view.zoom + view.x, wy = y / view.zoom + view.y;
  view.zoom = Math.max(.25, Math.min(8, zoom));
  view.x = wx - x / view.zoom;
  view.y = wy - y / view.zoom;
  hold();
}
function fit() {
  view.zoom = Math.max(.25, Math.min(canvas.width / (level.width + 40), canvas.height / (level.height + 40)));
  hold();
}
async function openPart(next) {
  if (part && level) views[partKey()] = { ...view };
  part = next;
  level = chosen = theirs = linking = joining = null;
  ofPart();
  showParts(); showSide();
  try { localStorage.part = partKey(); } catch { }
  const found = await ask(`/level/${next.level}.json`);
  if (part !== next) return;
  found.side = Math.min(0, ...found.layers.map(l => l.left));
  level = found;
  showNew();
  size();
  if (views[partKey()]) view = { ...views[partKey()] };
  else {
    const ratio = devicePixelRatio || 1;
    view.zoom = Math.max(ratio, Math.min(3 * ratio, canvas.height / Math.min(level.height + 40, 300)));
    const at = flagNow();
    view.x = at.x - 80;
    view.y = level.height - at.y - canvas.height / view.zoom * .62;
  }
  hold();
  showHint();
}

// ----- The mouse.
function over(x, y) {
  const wx = fromX(x), wy = fromY(y), ratio = devicePixelRatio || 1;
  const hit = (place, one, flip) => {
    const b = boxOf(one, flip), dx = wx - place.x, dy = place.y - wy;
    return dx >= b.l - 3 && dx <= b.r + 3 && dy >= b.t - 3 && dy <= b.b + 5;
  };
  // The one selected first: those of two waves can be at one place.
  if (chosen && hit(chosen, iconOf(chosen), chosen.look === "right")) return { mine: chosen };
  if (theirs && theirs.nth && hit(spotOf(theirs), theirIcon(theirs), false)) return { theirs };
  for (let i = here.length - 1; i >= 0; --i) if (hit(here[i], iconOf(here[i]), here[i].look === "right")) return { mine: here[i] };
  const fight = $("showfights").checked && fightsHere().find(({ tag: t }) => t && x >= t.x - 4 && x <= t.x + t.w + 4 && y >= t.y - 4 && y <= t.y + t.h + 4);
  if (fight) return { theirs: fight };
  const at = flagNow(), dx = x - toX(at.x), dy = y - toY(at.y);
  if (dx > -12 * ratio && dx < 30 * ratio && dy < 8 * ratio && dy > -48 * ratio) return { flag: true };
  for (let i = level.originals.length - 1; i >= 0; --i) {
    const one = level.originals[i];
    if (one.what !== "lock" && (one.what === "enemy" ? $("showtheirs") : $("showthings")).checked && hit(spotOf(one), theirIcon(one), false)) return { theirs: one };
  }
  return {};
}
function where(event) {
  const box = canvas.getBoundingClientRect(), ratio = devicePixelRatio || 1;
  const inside = event.clientX >= box.left && event.clientX < box.right && event.clientY >= box.top && event.clientY < box.bottom;
  return { x: (event.clientX - box.left) * ratio, y: (event.clientY - box.top) * ratio, inside, free: event.altKey };
}
canvas.addEventListener("pointerdown", event => {
  if (!level) return;
  const at = where(event), found = over(at.x, at.y), moveView = () => ({ what: "view", x: at.x, y: at.y, vx: view.x, vy: view.y });
  canvas.setPointerCapture(event.pointerId);
  if (event.button === 2) return armed || joining || placing || swapping ? arm(null) : found.mine ? erase(found.mine) : found.theirs && found.theirs.free && takeAway(found.theirs);
  if (event.button === 1) { event.preventDefault(); drag = moveView(); return; }
  if (linking) {
    const place = linking, first = found.mine;
    linking = null;
    if (first && first !== place) {
      change(() => {
        if (!first.id) first.id = Math.max(0, ...places.map(p => p.id || 0)) + 1;
        place.after = first.id;
        place.fight = 0;
        if (first.after === place.id) first.after = 0;
      });
    }
    showHint(); showSide();
    return;
  }
  if (placing) { placing = false; showHint(); showNew(); return newFight(fromX(at.x), fromY(at.y)); }
  if (armed && !(found.theirs && found.theirs.what === "lock")) return add(armed, settle(armed, fromX(at.x), fromY(at.y), at.free));
  if (armed || joining || swapping) arm(null);
  if (found.mine) {
    chosen = found.mine;
    theirs = null;
    drag = { what: "mine", place: chosen, dx: fromX(at.x) - chosen.x, dy: fromY(at.y) - chosen.y, before: JSON.stringify(places), moved: false };
  } else if (found.flag) drag = { what: "flag" };
  else {
    theirs = found.theirs || null; chosen = null;
    const at_ = theirs && spotOf(theirs);
    if (theirs && theirs.own) drag = { what: "fight", one: theirs, x: fromX(at.x), y: fromY(at.y), from: cameraOf(theirs), its: inFight(theirs).map(p => [p, p.x, p.y]), before: JSON.stringify(places), moved: false };
    else drag = theirs && theirs.free && !isGone(theirs) ? { what: "theirs", place: theirs, dx: fromX(at.x) - at_.x, dy: fromY(at.y) - at_.y, before: JSON.stringify(places), moved: false } : moveView();
  }
  showSide();
});
window.addEventListener("pointermove", event => {
  if (!level) return;
  const at = where(event);
  pointer = { ...at };
  if (carried) {
    carried.moved ||= Math.hypot(event.clientX - carried.x, event.clientY - carried.y) > 6;
    if (carried.moved && armed !== carried.kind) arm(carried.kind);
  }
  if (drag) {
    if (drag.what === "view") { view.x = drag.vx - (at.x - drag.x) / view.zoom; view.y = drag.vy - (at.y - drag.y) / view.zoom; hold(); }
    else if (drag.what === "flag") flags[partKey()] = settle("soldier", fromX(at.x), fromY(at.y), at.free);
    else if (drag.what === "theirs") {
      const to = settleTheirs(drag.place, fromX(at.x) - drag.dx, fromY(at.y) - drag.dy, at.free), was = spotOf(drag.place);
      if (to.x !== was.x || to.y !== was.y) { putTheirs(drag.place, to); drag.moved = true; }
    } else if (drag.what === "fight") {  // With all that comes in it.
      const [x, y] = drag.from, to = cameraNear(x + fromX(at.x) - drag.x, y + fromY(at.y) - drag.y);
      if (to.x !== drag.one.line.x || to.y !== drag.one.line.y) {
        Object.assign(drag.one.line, to);
        for (const [place, px, py] of drag.its) Object.assign(place, settle(place.kind, px + to.x - x, py + to.y - y, false));
        drag.moved = true;
      }
    } else {
      const to = settle(drag.place.kind, fromX(at.x) - drag.dx, fromY(at.y) - drag.dy, at.free);
      if (to.x !== drag.place.x || to.y !== drag.place.y) { Object.assign(drag.place, to); drag.moved = true; }
    }
  } else if (at.inside && event.target === canvas) {
    const found = over(at.x, at.y);
    pointer.over = found.mine;
    pointer.overTheirs = found.theirs;
    pointer.overFlag = found.flag;
    canvas.style.cursor = armed || placing ? "copy" : found.theirs && found.theirs.own ? "grab" : linking ? "crosshair" : found.mine || found.flag || (found.theirs && found.theirs.free && !isGone(found.theirs)) ? "grab" : found.theirs ? "pointer" : "default";
  }
});
window.addEventListener("pointerup", event => {
  if (drag && ["mine", "theirs", "fight"].includes(drag.what) && drag.moved) { remember(drag.before); changed(); }
  drag = null;
  if (!carried) return;
  const at = where(event), was = carried;
  carried = null;
  if (!was.moved) return arm(was.was ? null : was.kind);
  const into = joining;
  arm(null);
  if (at.inside && level) add(was.kind, settle(was.kind, fromX(at.x), fromY(at.y), at.free), into);
});
window.addEventListener("pointercancel", () => { drag = carried = null; });
canvas.addEventListener("contextmenu", event => event.preventDefault());
canvas.addEventListener("wheel", event => {
  event.preventDefault();
  if (!level) return;
  const at = where(event);
  if (event.shiftKey || Math.abs(event.deltaX) > Math.abs(event.deltaY)) { view.x += (event.deltaX || event.deltaY) / view.zoom; hold(); }
  else zoomTo(view.zoom * Math.exp(-event.deltaY * .0015), at.x, at.y);
}, { passive: false });
let smallDown = false;
function goSmall(event) {
  const box = small.getBoundingClientRect(), ratio = devicePixelRatio || 1;
  view.x = ((event.clientX - box.left) * ratio - smallX) / smallScale - canvas.width / view.zoom / 2;
  view.y = ((event.clientY - box.top) * ratio - smallY) / smallScale - canvas.height / view.zoom / 2;
  hold();
}
small.addEventListener("pointerdown", event => { if (!level) return; smallDown = true; small.setPointerCapture(event.pointerId); goSmall(event); });
small.addEventListener("pointermove", event => smallDown && level && goSmall(event));
small.addEventListener("pointerup", () => { smallDown = false; });
window.addEventListener("keydown", event => {
  if (!level) return;
  const key = event.key.toLowerCase(), control = event.ctrlKey || event.metaKey;
  if (key === "escape") { if (armed || joining || linking || placing || swapping) { linking = null; arm(null); showSide(); return; } chosen = theirs = null; showSide(); showHint(); return; }
  if (control && "zyd".includes(key)) {
    event.preventDefault();
    if (key === "z" && !event.shiftKey) turnBack(undo, redo);
    else if (key === "d") chosen && twin();
    else turnBack(redo, undo);
    return;
  }
  if (event.target.matches("input[type=range]")) return;
  const free = !chosen && theirs && theirs.free ? theirs : null;
  if ((key === "delete" || key === "backspace") && (chosen || free || (theirs && theirs.own))) { event.preventDefault(); chosen ? erase(chosen) : free ? takeAway(free) : clearFight(theirs); }
  else if (key.startsWith("arrow")) {
    const dx = key === "arrowleft" ? -1 : key === "arrowright" ? 1 : 0, dy = key === "arrowup" ? 1 : key === "arrowdown" ? -1 : 0, by = event.shiftKey ? 8 : 1;
    event.preventDefault();
    if (chosen) change(() => { chosen.x += dx * by; chosen.y += dy * by; });
    else if (free && !isGone(free)) { const { x, y } = spotOf(free); change(() => putTheirs(free, { x: x + dx * by, y: y + dy * by })); }
    else { view.x += dx * 60; view.y -= dy * 60; hold(); }
  }
});

// ----- What is around the map.
function make(name, more = {}, ...inside) {
  const one = document.createElement(name);
  for (const [key, value] of Object.entries(more)) {
    if (key === "on") one.addEventListener("click", value);
    else if (key === "className") one.className = value;
    else one.setAttribute(key, value);
  }
  one.append(...inside.filter(i => i !== null && i !== undefined));
  return one;
}
function arm(kind) {
  if (kind && swapping) return swapTheirs(kind);
  armed = kind;
  placing = false;
  showNew();
  if (!kind) joining = swapping = null;
  document.querySelectorAll(".kind").forEach(b => b.setAttribute("aria-pressed", b.dataset.kind === kind));
  if (kind) { chosen = linking = null; if (!joining) theirs = null; showSide(); }
  showHint();
}
// One of the player's like one of the game's in a fight: in the same wave, where it is seen, and from above if that one is.
const FROM_ABOVE = 150, fightOf = one => fightsHere().find(f => f.fight === one.fight), isAbove = (one, at) => at.y - cameraOf(fightOf(one))[1] >= FROM_ABOVE;  // In spawns.cpp and view.cpp, what is put that high falls from out of the view.
function addLike(one, kind, also) {
  const at = spotOf(one), [left, , w] = seenFrom(...cameraOf(fightOf(one))), { colors, moves, flies, rolls } = kinds[kind];
  add(kind, settle(kind, Math.max(left + 16, Math.min(left + w - 16, at.x)), at.y), { fight: one.fight, wave: one.wave, color: one.color && colors ? COLORS[one.color] : "green", from: isAbove(one, at) && moves && !flies && !rolls ? "sky" : "place" }, also);
}
function swapTheirs(kind) {
  const one = swapping;
  swapping = carried = null;
  addLike(one, kind, () => putTheirs(one, GONE));
  showHint();
}
function showNew() { const one = $("newfight"); if (one) { one.setAttribute("aria-pressed", placing); one.disabled = !level || !level.fights; one.title = level && !level.fights ? T.nofights : ""; } }
function showHint() {
  const text = placing ? T.placing : swapping ? T.swapping : linking ? T.link : joining && !armed ? joining.wave ? T.joining(joining.wave) : T.joiningend : armed ? joining && joining.wave === 0 ? T.stampend(nameOf(armed)) : T.stamp(nameOf(armed), joining && joining.wave) : here.length ? "" : T.idle;
  $("hint").textContent = text;
  $("hint").hidden = !text;
}
function showList() {
  $("list").append(make("h2", {}, T.fights), make("button", { className: "wide", id: "newfight", "aria-pressed": "false", on: () => { const now = !placing; arm(null); placing = now; showNew(); showHint(); } }, T.newfight));
  for (const group of ["soldiers", "vehicles", "others", "sea", "givers"]) {
    const grid = make("div", { className: "grid" });
    for (const kind of data.kinds.filter(k => k.group === group)) {
      const face = make("canvas", { width: 96, height: 66 }), button = make("button", { className: "kind", "aria-pressed": "false" }, face, make("span", {}, kind[LANG]));
      button.dataset.kind = kind.name;
      button.addEventListener("pointerdown", event => {
        if (event.button !== 0) return;
        event.preventDefault();
        carried = { kind: kind.name, was: armed === kind.name, x: event.clientX, y: event.clientY, moved: false };
      });
      button.addEventListener("keydown", event => { if (event.key === "Enter" || event.key === " ") { event.preventDefault(); arm(armed === kind.name ? null : kind.name); } });
      grid.append(button);
      faces.push({ face, button, name: kind.icon || `${kind.type}_${kind.sizes.length ? 1 : 0}`, drawn: false, moving: false });
    }
    $("list").append(make("h2", {}, T[group]), grid);
  }
}
function paintFaces() {
  requestAnimationFrame(paintFaces);
  for (const one of faces) {
    const found = icon(one.name), moves = one.button.matches(":hover") || one.button.getAttribute("aria-pressed") === "true";
    if (!found || (one.drawn && !moves && !one.moving) || !found.image.complete || !found.image.naturalWidth) continue;
    const c = one.face.getContext("2d"), { x, y, face: [l, t, r, b] } = found.how, room = Math.min(94 / (r - l), 64 / (b - t)), scale = room >= 2 ? 2 : room >= 1.5 ? 1.5 : room >= 1 ? 1 : room;
    c.imageSmoothingEnabled = scale < 1;
    c.clearRect(0, 0, 96, 66);
    drawThing(c, found, Math.round(48 + (x - (l + r) / 2) * scale), Math.round(65 - (b - y) * scale), scale, false, moves);
    one.drawn = true;
    one.moving = moves;
  }
}
// How many changes of the player's each part has: what they put or changed, and what they took out of what spawns.txt came with, which is not theirs. One of those moved or given
// something else is one change and not two.
function changesByPart() {
  const own = {}, add = (p, n) => { const key = `${p.mission}:${p.part}`; own[key] = (own[key] || 0) + n; };
  const came = [...data.came || []], theirs = [];
  for (const p of places) {
    const at = came.findIndex(c => Object.keys(c).every(k => k === "id" || String(c[k]) === String(p[k])));
    if (at >= 0) came.splice(at, 1); else theirs.push(p);
  }
  for (const p of theirs) add(p, 1);
  for (const c of came) {
    const at = theirs.findIndex(p => p.mission === c.mission && p.part === c.part && p.kind === c.kind && (c.kind !== "contents" || (p.type === c.type && p.x === c.x && p.y === c.y)));
    if (at >= 0) theirs.splice(at, 1); else add(c, 1);
  }
  return own;
}
function showParts() {
  const own = changesByPart(), chip = n => n ? [make("i", { "aria-hidden": "true" }, String(n))] : [];
  $("missions").replaceChildren(...[0, 1, 2, 3, 4, 5].map(m => {
    const changed = data.parts.filter(p => p.mission === m && own[`${p.mission}:${p.part}`]).length, name = m < 5 ? `${T.mission} ${m + 1}` : T.dungeon, label = changed ? `${name} · ${T.changedparts(changed)}` : name;
    return make("button", { "aria-pressed": m === part.mission, title: label, "aria-label": label, on: () => go(data.parts.find(p => p.mission === m)) }, name, ...chip(changed));
  }));
  $("parts").className = data.parts.filter(p => p.mission === part.mission).length > 30 ? "many" : "";
  $("parts").replaceChildren(...data.parts.filter(p => p.mission === part.mission).map(p => {
    const count = own[`${p.mission}:${p.part}`] || 0, label = `${T.part} ${p.part} · ${count ? T.count(count) : T.nochanges}`;
    return make("button", { "aria-pressed": p === part, title: label, "aria-label": label, on: () => go(p) }, String(p.part), ...chip(count));
  }));
}
const go = next => openPart(next).catch(error => say(T.failed + error.message, true));
function showButtons() { $("undo").disabled = !undo.length; $("redo").disabled = !redo.length; }
function segment(options, now, set) {
  return make("div", { className: "seg" }, ...options.map(([value, label, more]) => make("button", { "aria-pressed": value === now, ...more, on: () => set(value) }, label)));
}
const row = (label, ...inside) => make("div", { className: "row" }, make("b", {}, label), ...inside);
function showMine(side) {
  const place = chosen, kind = kinds[place.kind], set = name => value => change(() => { place[name] = value; });
  side.append(make("h2", {}, kind[LANG]), make("p", {}, `${place.x}, ${place.y}`));
  if (kind.gives) return showGiver(side, place, kind, set);
  if (kind.doors.length) side.append(row(T.door, segment(kind.doors.map(d => [d, T.doors[d]]), place.door, set("door"))));
  if (kind.crews.length) side.append(row(T.crew, segment(kind.crews.map(c => [c, T.crews[c]]), place.crew, set("crew"))));
  if (kind.colors && place.crew !== "nobody") side.append(row(kind.crews.length ? T.crewcolor : T.color, segment(COLORS.map((c, i) => [c, "", { className: "dot", title: T.colors[i], "aria-label": T.colors[i], style: `background:${SWATCH[i]}` }]), place.color, set("color"))));
  side.append(row(T.look, segment([["left", T.left], ["right", T.right]], place.look, set("look"))));
  // What it is doing only counts for one that is there from the start, so one puts the other out.
  if (kind.starts.length > 1) side.append(row(T.start, segment(kind.starts.map(s => [s, T.starts[s]]), place.start, v => change(() => { place.start = v; if (v !== "stand") { place.from = "place"; if (place.fight) place.times = 1; } }))));
  if (place.start === "cover") side.append(make("p", {}, T.covered));
  const still = place.fight && stays(place);
  if (still) side.append(make("p", {}, T.staying));
  else if (kind.falls) side.append(make("p", {}, T.sky));
  else if (place.kind === "diver") side.append(make("p", {}, T.water));
  else if (kind.moves) {
    const ways = ["place", "left", "right", ...(kind.flies || kind.rolls ? [] : ["sky"])];
    side.append(row(T.from, segment(ways.map(f => [f, f === "place" && place.fight ? T.nearest : T.froms[f]]), place.from, v => change(() => { place.from = v; if (v !== "place") place.start = "stand"; }))));
  }
  if (!still) side.append(row(T.times, segment([[1, "1"], [2, "2"], [3, "3"], [5, "5"], [10, "10"], [0, T.endless]], place.times, set("times"))));
  if (place.times !== 1) {
    const label = make("b", {}, `${T.wait}: ${T.seconds(place.wait)}`), range = make("input", { type: "range", min: 0, max: 30, value: place.wait, "aria-label": T.wait });
    range.addEventListener("input", () => { label.textContent = `${T.wait}: ${T.seconds(+range.value)}`; });
    range.addEventListener("change", () => set("wait")(+range.value));
    side.append(make("div", { className: "row" }, label, range));
  }
  const first = place.after && here.find(p => p.id === place.after), fights = fightsHere();
  side.append(row(T.when, segment([["near", T.near], ["after", T.after], ...(fights.length ? [["fight", T.infight]] : [])], place.fight ? "fight" : first || linking === place ? "after" : "near", v => {
    linking = v === "after" ? place : null;
    showHint();
    if (v === "fight" ? place.fight : v === "after" || !(place.after || place.fight)) return showSide();
    change(() => {
      place.after = 0;
      place.fight = v === "fight" ? fightNear(place).fight : 0;
      place.wave = 1;
      if (place.fight && stays(place)) place.times = 1;
    });
  }), first ? make("p", { style: "margin:6px 0 0" }, T.afterwho(nameOf(first.kind))) : null));
  const fight = place.fight && fights.find(one => one.fight === place.fight);
  if (fight) {
    if (fights.length > 1) side.append(row(T.fightname, segment(fights.map(one => [one.fight, fightShort(one.fight)]), place.fight, v => change(() => { place.fight = v; place.wave = 1; }))));
    side.append(row(T.wave, segment([...Array(wavesOf(fight)).keys()].map(i => [i + 1, String(i + 1)]), place.wave, set("wave"))), whoComes(place.fight, place.wave));
    if (!still) side.append(make("p", {}, place.times === 0 ? T.unending : T.waits));
  }
  side.append(buttonsOf(place));
}
const buttonsOf = place => make("div", { className: "two" }, make("button", { className: "wide", on: twin }, T.copy), make("button", { className: "wide bad", on: () => erase(place) }, T.remove));
// One that gives something is there as one arrives, or comes down once a fight is over.
function whenGiver(place) {
  const fights = fightsHere();
  if (!fights.length) return [];
  return [row(T.when, segment([["near", T.near], ["end", T.atend]], place.fight ? "end" : "near", v => v === (place.fight ? "end" : "near") || change(() => { place.fight = v === "end" ? fightNear(place).fight : 0; place.wave = place.fight ? 0 : 1; }))),
    ...(place.fight && fights.length > 1 ? [row(T.fightname, segment(fights.map(one => [one.fight, fightShort(one.fight)]), place.fight, v => change(() => { place.fight = v; })))] : [])];
}
function showGiver(side, place, kind, set) {
  side.append(...whenGiver(place));
  if (kind.sizes.length) {
    side.append(make("p", {}, T.unseen), row(T.size, segment(kind.sizes.map(s => [s, T.sizes[s]]), place.size, set("size"))), row(T.tough, segment(kind.toughs.map(s => [s, T.toughs[s]]), place.tough, set("tough"))));
  }
  if (kind.looks) side.append(row(T.look, segment([["left", T.left], ["right", T.right]], place.look, set("look"))));
  if (kind.ropes.length) side.append(row(T.rope, segment(kind.ropes.map(r => [r, T.ropes[r]]), place.rope, set("rope"))));
  if (kind.always) return side.append(make("p", {}, T.joins), buttonsOf(place));
  if (kind.several) {
    const has = thingsOf(place), press = name => {
      const now = has.includes(name) ? has.filter(one => one !== name) : [...has, name];
      if (now.length > kind.several) say(T.toomany(kind.several), true); else if (now.length) set("gives")(now.join(","));
    };
    side.append(make("p", {}, T.rumi), row(T.carries, itemsToChoose(place.gives, press, kind.type)));
  } else side.append(row(T.gives, itemsToChoose(place.gives, set("gives"), kind.type)));
  if (!kind.several && itemNamed(place.gives).number === data.joins) side.append(make("p", {}, T.joins));
  else side.append(row(kind.several ? T.howmanyshot : place.kind === "hiddenold" || place.kind === "hiddenrookie" ? T.howmanywho : T.howmany, segment(AMOUNTS.map(n => [n, String(n)]), place.amount, set("amount"))));
  side.append(buttonsOf(place));
}
// All that can be in one, each a button with its picture. What it has now is a name, or several with commas.
function itemsToChoose(now, set, type) {
  return make("div", { className: "items" }, ...data.items.filter(item => item.number !== data.joins || data.joiners.includes(type)).map(item => {
    const found = icon(`i${item.number}`), button = face(found, 1, null, item[LANG], () => set(item.name));
    button.setAttribute("aria-pressed", (now || "").split(",").includes(item.name));
    return button;
  }));
}
// What one of the game's own has, and what to put in its place.
function showInside(side, one) {
  const swap = swapOf(one), many = manyIn(one), times = n => n > 1 ? ` ×${n}` : "", put = (name, amount = many) => change(() => {
    if (swap) places.splice(places.indexOf(swap), 1);
    if (name) places.push({ mission: part.mission, part: part.part, x: one.x, y: one.y, kind: "contents", type: one.type, gives: name, amount: amount === (one.many || 1) ? 0 : amount });
  });
  side.append(make("p", {}, `${T.has}: ${itemTitle(one.gives)}${times(one.many || 1)}. ${one.gives >= CARD ? T.nothing : ""}`));
  if (swap) side.append(make("p", { className: "now" }, `${T.now}: ${itemTitle(inside(one))}${times(many)}.`));
  side.append(row(T.instead, itemsToChoose(swap ? swap.gives : null, name => put(name), one.type)));
  const kept = itemNumbered(inside(one));  // Not for a card, which gives nothing.
  if (kept && kept.number === data.joins) side.append(make("p", {}, T.joins));
  else if (kept) side.append(row(HIDDENWHO.includes(one.type) ? T.howmanywho : T.howmany, segment(AMOUNTS.map(n => [n, String(n)]), many, n => put(n === (one.many || 1) && kept.number === one.gives ? null : kept.name, n))));
  if (swap) side.append(make("button", { className: "wide", on: () => put(null) }, T.asitwas));
}
// Who comes in a wave: the game's, all alike together, and the player's, each a button to it.
function face(one, how_many, place, name = place ? nameOf(place.kind) : "", press = () => { chosen = place; theirs = null; arm(null); showSide(); }) {
  const picture = make("canvas", { width: 52, height: 39 });
  const draw = () => {
    const { x, y, face: [l, t, r, b] } = one.how, scale = Math.min(1, 48 / (r - l), 36 / (b - t)), c = picture.getContext("2d");
    drawThing(c, one, Math.round(26 + (x - (l + r) / 2) * scale), Math.round(38 - (b - y) * scale), scale, false, false);
  };
  if (one) one.image.complete && one.image.naturalWidth ? draw() : one.image.addEventListener("load", draw);
  return make(name ? "button" : "div", name ? { className: "one", title: name, "aria-label": name, on: press } : { className: "one" },
    picture, how_many === 0 ? make("i", {}, "∞") : how_many > 1 ? make("i", {}, `×${how_many}`) : null);
}
function whoComes(fight, wave) {
  const groups = new Map(), nobody = !level.originals.some(one => one.fight === fight && one.wave === wave && one.what !== "lock");
  for (const one of level.originals) {
    if (one.fight !== fight || one.wave !== wave || one.what === "lock") continue;
    const key = one.nth ? groups.size : `${one.type}_${one.color || 0}`;  // Each that can be changed by itself.
    groups.set(key, [...(groups.get(key) || []), one]);
  }
  const faces_ = [...groups.values()].map(([one, ...more]) => {
    const box = one.nth ? face(theirIcon(one), 1, null, one[LANG], () => { arm(null); chosen = null; theirs = one; showSide(); }) : face(theirIcon(one), more.length + 1);
    box.title = one[LANG];
    box.classList.add("game");
    if (one.nth && isGone(one)) box.classList.add("gone");
    return box;
  });
  const mine = here.filter(p => p.fight === fight && p.wave === wave).map(p => face(iconOf(p), p.times, p));
  return make("div", { className: "who" }, ...(faces_.length || mine.length ? faces_ : [wave === 0 || !nobody || wave > (level.originals.find(o => o.what === "lock" && o.fight === fight)?.waves || 0) ? wave ? T.empty : T.nothingyet : T.nobody]), ...mine);
}
function showFight(side) {
  const one = theirs, { fight } = one, waves = wavesOf(one), least = one.own ? 1 : one.waves;
  side.append(make("h2", {}, fightName(fight)), make("p", {}, one.own ? T.ownsays : T.fight));
  if (!one.own && !one.waves) return side.append(make("p", {}, T.original));
  const join = wave => () => { arm(null); joining = { fight, wave }; showHint(); };
  for (let wave = 1; wave <= waves; ++wave) {
    const drop = wave > (one.own ? 0 : one.waves) && waves > least ? make("button", { className: "drop", title: T.dropwave, "aria-label": T.dropwave, on: () => dropWave(one, wave) }, "×") : null;
    side.append(make("div", { className: "wave" }, drop, make("b", {}, T.waveof(wave)), whoComes(fight, wave), make("button", { className: "wide", on: join(wave) }, T.addhere)));
  }
  if (waves < data.own.waves) side.append(make("button", { className: "wide", style: "margin-bottom:12px", on: () => change(() => setWaves(one, waves + 1)) }, T.addwave));
  side.append(make("div", { className: "wave" }, make("b", {}, T.prize), whoComes(fight, 0), make("button", { className: "wide", on: join(0) }, T.addprize)));
  side.append(make("button", { className: "wide go", id: "try", on: () => tryFight(one) }, T.tryit), make("p", { id: "tried", role: "status" }));
  if (one.own || isChanged(one)) side.append(make("button", { className: `wide${one.own ? " bad" : ""}`, on: () => clearFight(one) }, one.own ? T.dropfight : T.asitwas));
  showTried();
}
// ----- A fight played by itself, with no window: whether it ends, and if not, for whom it waits.
const isTried = one => tried && tried.mission === part.mission && tried.part === part.part && tried.fight === one.fight;
const listed = who => who.map(one => `${one.kind ? kinds[one.kind] ? nameOf(one.kind) : one.kind : one[LANG]} (${one.x}, ${one.y})`).join(", ");
function triedSays({ state, wave, waves, frames, lost, left, error }) {
  if (state === "starting") return [T.trying, ""];
  if (state === "running") return [wave ? T.tryingwave(wave, waves) : T.trying, ""];
  if (state === "over") return lost.length ? [T.trylost(listed(lost)), "wrong"] : [T.tryover(waves, Math.max(1, Math.round(frames / 60))), "right"];
  if (state === "stuck") return [left.length ? T.trystuck(wave, listed(left)) : T.trystuckalone(wave), "wrong"];
  return [state === "never" ? T.trynever : state === "cut" ? wave ? T.trycut(wave) : T.trynever : T.failed + (error || ""), "wrong"];
}
function showTried() {
  const box = $("tried");
  if (!box || !theirs || theirs.what !== "lock") return;
  const [text, kind] = isTried(theirs) ? triedSays(tried) : ["", ""];
  box.textContent = text; box.className = kind; box.hidden = !text;
  $("try").disabled = !!tried && ["starting", "running"].includes(tried.state);
}
async function tryFight(one) {
  const which = { mission: part.mission, part: part.part, fight: one.fight };
  tried = { ...which, state: "starting" };
  showTried();
  try {
    clearTimeout(saving);
    await ask("/save", { places });
    await ask("/try", which);
    do {
      await new Promise(done => setTimeout(done, 300));
      tried = await ask("/try");
      showTried();
    } while (["starting", "running"].includes(tried.state));
  } catch (error) { tried = null; showTried(); say(T.failed + error.message, true); }
}
// One that only comes with some fights over, and those are further on: who goes by for the first time does not see it.
const comesBack = one => one.x < (level.originals.filter(o => o.what === "lock" && o.box).map(o => o.box[0]).sort((a, b) => a - b)[one.over - 1] ?? 0);
// The game's own come in from out of its picture. One put inside of what is seen is there all of a sudden.
function popsIn(one, at) {
  const [x, y, w] = seenFrom(...cameraOf(fightOf(one)));
  return at.x > x + 12 && at.x < x + w - 12 && at.y > y && !isAbove(one, at);
}
function showTheirs(side) {
  if (theirs.what === "lock") return showFight(side);
  const one = theirs, same = kindOfTheirs(one), at = spotOf(one), move = moveOf(one);
  side.append(make("h2", {}, one[LANG]), make("p", {}, `${at.x}, ${at.y}`));
  if (one.over) side.append(make("p", {}, comesBack(one) ? T.goback(one.over) : T.onlyafter(one.over)));
  else if (one.fight || one.what === "enemy") side.append(make("p", {}, one.fight ? T.comes(fightName(one.fight), one.wave) : T.alone));
  if (one.free) {
    side.append(make("p", {}, isGone(one) ? T.takenout : T.free));
    if (one.nth && one.wave && move && !isGone(one) && popsIn(one, at)) side.append(make("p", { className: "wrong" }, T.popsin));
    if (one.number && isGone(one)) side.append(make("p", { className: "wrong" }, T.notall));
    if (move) side.append(make("button", { className: "wide", on: () => change(() => putTheirs(one, null)) }, T.asitwas));
    if (!isGone(one)) side.append(make("button", { className: "wide bad", on: () => takeAway(one) }, T.takeout));
    if (one.nth && !isGone(one)) side.append(make("button", { className: "wide", on: () => { arm(null); swapping = one; showHint(); } }, T.swap));
    if (one.gives && !isGone(one)) { side.append(make("div", { style: "height:14px" })); showInside(side, one); }
  } else if (one.gives) showInside(side, one);
  else side.append(make("p", {}, T.original));
  if (one.over) side.append(make("button", { className: "wide", on: () => play(settle("soldier", one.x + (comesBack(one) ? 100 : -60), one.y + 8), one.over) }, T.playover(one.over)));
  if (same && one.what === "enemy") {
    side.append(make("button", { className: "wide", on: () => one.nth ? addLike(one, same.name) : add(same.name, settle(same.name, at.x + 24, at.y), { color: same.colors ? COLORS[one.color || 0] : "green" }) }, T.mineof));
  }
}
function showSide() {
  const side = $("side"), was = side.hidden;
  side.replaceChildren();
  side.hidden = !chosen && !theirs;
  if (chosen) showMine(side);
  else if (theirs) showTheirs(side);
  if (was !== side.hidden && level) { size(); hold(); }
}

// ----- The game.
async function play(at = flagNow(), over = 0) {
  if (starting || !level) return;
  starting = true;
  showPlay();
  try {
    clearTimeout(saving);
    await ask("/save", { places });
    await ask("/play", { mission: part.mission, part: part.part, x: Math.round(at.x), y: Math.round(at.y), invincible: $("safe").checked, over });
  } catch (error) { say(T.failed + error.message, true); }
  starting = false;
  showPlay();
}
function showPlay() {
  $("play").disabled = starting;
  $("play").lastElementChild.textContent = starting ? (live.doing === "first" ? T.first : T.starting) : live.running ? T.again : T.play;
  $("stop").hidden = !live.running || starting;
}
async function watch() {
  try { live = await ask("/live"); } catch { live = { running: false }; }
  showPlay();
  setTimeout(watch, starting ? 400 : live.running ? 120 : 1500);
}

async function start() {
  data = await ask("/data.json");
  for (const kind of data.kinds) kinds[kind.name] = kind;
  places = data.places;
  document.querySelectorAll("[data-t]").forEach(one => { one.textContent = T[one.dataset.t]; });
  $("stop").textContent = T.stop;
  for (const [id, text, run] of [["undo", T.undo, () => turnBack(undo, redo)], ["redo", T.redo, () => turnBack(redo, undo)], ["in", T.zoomin, () => level && zoomTo(view.zoom * 1.4)],
    ["out", T.zoomout, () => level && zoomTo(view.zoom / 1.4)], ["fit", T.fit, () => level && fit()]]) {
    $(id).title = text;
    $(id).setAttribute("aria-label", text);
    $(id).onclick = run;
  }
  $("play").onclick = () => play();
  $("stop").onclick = () => ask("/stop", {}).catch(error => say(T.failed + error.message, true));
  let last;
  try { last = localStorage.part; } catch { }
  part = data.parts.find(p => `${p.mission}:${p.part}` === last) || data.parts[0];
  showList(); showButtons(); showPlay();
  await openPart(part);
  if (data.wrong.length) say(T.wrong + data.wrong.join("; "), true);
  new ResizeObserver(() => { if (level) { size(); hold(); } }).observe($("map"));
  paint(); paintFaces(); watch();
}
start().catch(error => say(T.failed + error.message, true));
