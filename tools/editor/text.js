"use strict";
// What the page says, in the browser's language: Spanish, or else English.
const TEXT = {
  es: {
    safe: "Invencible", play: "Jugar desde acá", again: "Jugar de nuevo", first: "Preparando el juego por primera vez…", starting: "Abriendo el juego…", stop: "Cerrar el juego",
    theirs: "Los del juego", things: "Prisioneros y objetos", fights: "Peleas", fightname: "Pelea", floors: "Pisos", mission: "Misión", dungeon: "Dungeon", part: "Parte",
    soldiers: "Soldados", others: "Otros", vehicles: "Vehículos", undo: "Deshacer (Ctrl+Z)", redo: "Rehacer (Ctrl+Y)", zoomin: "Acercar", zoomout: "Alejar", fit: "Ver todo el nivel",
    idle: "Arrastrá un enemigo al nivel. Arrastrá el fondo para moverte y usá la rueda para acercarte.", stamp: n => `${n}: hacé clic donde lo querés. Escape para soltarlo.`,
    link: "Hacé clic en el enemigo tuyo que tiene que morir primero. Escape para cancelar.",
    color: "Color", colors: ["Verde", "Amarillo", "Azul", "Rojo"], look: "Mira hacia", left: "La izquierda", right: "La derecha",
    crew: "Quién sale cuando lo rompés", crews: { any: "Al azar", soldier: "Un soldado", rocket: "Uno con lanzacohetes", nobody: "Nadie" }, crewcolor: "Color del que sale",
    start: "Qué está haciendo", starts: { stand: "Atento", chat: "Charlando", lookout: "Vigilando", cover: "Cubierto", prone: "Cuerpo a tierra" },
    from: "Cómo entra", froms: { place: "Ya está ahí", left: "Por la izquierda", right: "Por la derecha", sky: "Cae de arriba" }, times: "Cuántos salen", endless: "Sin fin", wait: "Espera entre uno y otro",
    seconds: n => n === 1 ? "1 segundo" : `${n} segundos`, when: "Cuándo sale", near: "Cuando llegás", after: "Cuando muere otro", afterwho: n => `Espera a que muera: ${n}`,
    copy: "Duplicar", remove: "Borrar", original: "Este es del juego y no se puede tocar.", alone: "Sale cuando te acercás.", wave: n => `Sale en una pelea, en la tanda ${n}.`, mineof: "Copiarlo como mío",
    fight: "La cámara se queda acá hasta que termina la pelea.", sky: "Baja en paracaídas sobre este lugar.", water: "Solo sirve en el agua.", covered: "Necesita un escalón justo delante, de 16 a 24 de alto.",
    flag: "Empezás acá", failed: "No se pudo: ", full: n => `En una parte entran hasta ${n}.`, lost: "el editor se cerró. Abrí de nuevo editor.cmd.", wrong: "Hay líneas de spawns.txt que no se entienden y se pierden al guardar: ",
    count: n => n === 1 ? "1 tuyo" : `${n} tuyos`
  },
  en: {
    safe: "Invincible", play: "Play from here", again: "Play again", first: "Getting the game ready for the first time…", starting: "Starting the game…", stop: "Close the game",
    theirs: "The game's", things: "Prisoners and items", fights: "Fights", fightname: "Fight", floors: "Floors", mission: "Mission", dungeon: "Dungeon", part: "Part",
    soldiers: "Soldiers", others: "Others", vehicles: "Vehicles", undo: "Undo (Ctrl+Z)", redo: "Redo (Ctrl+Y)", zoomin: "Zoom in", zoomout: "Zoom out", fit: "See the whole level",
    idle: "Drag an enemy onto the level. Drag the background to move, and use the wheel to zoom.", stamp: n => `${n}: click where you want it. Escape to let go.`,
    link: "Click on the enemy of yours that has to die first. Escape to cancel.",
    color: "Color", colors: ["Green", "Yellow", "Blue", "Red"], look: "Looks to the", left: "Left", right: "Right",
    crew: "Who comes out once broken", crews: { any: "At random", soldier: "A soldier", rocket: "One with a rocket", nobody: "Nobody" }, crewcolor: "Color of who comes out",
    start: "What it is doing", starts: { stand: "Alert", chat: "Chatting", lookout: "On the look-out", cover: "Behind cover", prone: "Lying down" },
    from: "How it comes in", froms: { place: "Already there", left: "From the left", right: "From the right", sky: "Falls from above" }, times: "How many come", endless: "No end", wait: "Wait between them",
    seconds: n => n === 1 ? "1 second" : `${n} seconds`, when: "When it comes", near: "As you get there", after: "Once another dies", afterwho: n => `It waits for this to die: ${n}`,
    copy: "Duplicate", remove: "Delete", original: "This one is the game's and cannot be changed.", alone: "It comes as you get near.", wave: n => `It comes in a fight, in wave ${n}.`, mineof: "Copy it as mine",
    fight: "The camera stays here until the fight is over.", sky: "It comes down on a parachute over this place.", water: "It only works in water.", covered: "It needs a step right ahead, 16 to 24 tall.",
    flag: "You start here", failed: "It did not work: ", full: n => `A part holds up to ${n}.`, lost: "the editor was closed. Open editor.cmd again.", wrong: "Some lines of spawns.txt make no sense and are lost on saving: ",
    count: n => n === 1 ? "1 of yours" : `${n} of yours`
  }
};
const LANG = (navigator.language || "es").toLowerCase().startsWith("es") ? "es" : "en", T = TEXT[LANG];
document.documentElement.lang = LANG;
