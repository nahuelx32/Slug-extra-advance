"use strict";
// What the page says, in the browser's language: Spanish, or else English.
const TEXT = {
  es: {
    safe: "Invencible", play: "Jugar desde acá", again: "Jugar de nuevo", first: "Preparando el juego por primera vez…", starting: "Abriendo el juego…", stop: "Cerrar el juego",
    theirs: "Los del juego", things: "Prisioneros y objetos", fights: "Peleas", fightname: "Pelea", floors: "Pisos", mission: "Misión", dungeon: "Dungeon", part: "Parte",
    soldiers: "Soldados", others: "Otros", sea: "Del agua", vehicles: "Vehículos", undo: "Deshacer (Ctrl+Z)", redo: "Rehacer (Ctrl+Y)", zoomin: "Acercar", zoomout: "Alejar", fit: "Ver todo el nivel",
    idle: "Arrastrá un enemigo al nivel. Arrastrá el fondo para moverte y usá la rueda para acercarte.", stamp: (n, wave) => `${n}: hacé clic donde lo querés${wave ? `, para la tanda ${wave}` : ""}. Escape para soltarlo.`,
    link: "Hacé clic en el enemigo tuyo que tiene que morir primero. Escape para cancelar.",
    color: "Color", colors: ["Verde", "Amarillo", "Azul", "Rojo"], look: "Mira hacia", left: "La izquierda", right: "La derecha",
    crew: "Quién sale cuando lo rompés", crews: { any: "Al azar", soldier: "Un soldado", rocket: "Uno con lanzacohetes", nobody: "Nadie" }, crewcolor: "Color del que sale",
    start: "Qué está haciendo", starts: { stand: "Atento", chat: "Charlando", lookout: "Vigilando", cover: "Cubierto", prone: "Cuerpo a tierra" },
    from: "Cómo entra", froms: { place: "Ya está ahí", left: "Por la izquierda", right: "Por la derecha", sky: "Cae de arriba" }, times: "Cuántos salen", endless: "Sin fin", wait: "Espera entre uno y otro",
    seconds: n => n === 1 ? "1 segundo" : `${n} segundos`, when: "Cuándo sale", near: "Cuando llegás", after: "Cuando muere otro", infight: "En la pelea", afterwho: n => `Espera a que muera: ${n}`,
    copy: "Duplicar", remove: "Borrar", original: "Este es del juego y no se puede tocar.", free: "Es del juego, y este lo podés cambiar: arrastralo para moverlo, o sacalo.", takeout: "Sacarlo", takenout: "Es del juego y lo sacaste: no aparece.", alone: "Sale cuando te acercás.", comes: (fight, n) => n ? `Sale en la ${fight.toLowerCase()}, en la tanda ${n}.` : `Sale al terminar la ${fight.toLowerCase()}.`, mineof: "Copiarlo como mío",
    fight: "La cámara se queda acá hasta que mueren todos. Cada tanda sale cuando termina la anterior.", fightof: n => `Pelea ${n}`, wave: "Tanda", waveof: n => `Tanda ${n}`,
    addhere: "Agregar uno tuyo", joining: n => `Elegí un enemigo de la lista y hacé clic donde lo querés: sale en la tanda ${n}. Escape para cancelar.`, nobody: "Los que ya estaban en el lugar",
    waits: "La tanda no termina hasta que muera.", nearest: "Por el lado más cerca", staying: "No se mueve: ya está ahí desde antes, y la tanda no termina hasta que muera.", unending: "Siguen saliendo hasta que termina la tanda. La pelea no los espera.", sky: "Baja en paracaídas sobre este lugar.", water: "Solo sirve en el agua.", covered: "Necesita un escalón justo delante, de 16 a 24 de alto.",
    flag: "Empezás acá", failed: "No se pudo: ", full: n => `En una parte entran hasta ${n}.`, lost: "el editor se cerró. Abrí de nuevo editor.cmd.", wrong: "Hay líneas de spawns.txt que no se entienden y se pierden al guardar: ",
    givers: "Prisioneros y escondites", gives: "Qué da", has: "En el juego tiene", now: "Ahora da", instead: "Poner en su lugar", asitwas: "Dejarlo como en el juego", card: name => `la carta ${name}`, other: "otra cosa", nothing: "En los modos arcade las cartas no hacen nada: es un buen lugar para otra cosa.",
    unseen: "En el juego no se ve: ponelo sobre algo del dibujo que se pueda romper, a la altura del disparo.", size: "Tamaño", sizes: { small: "Chico", medium: "Mediano", large: "Grande" }, tough: "Cuánto aguanta", toughs: { weak: "Poco", normal: "Normal", strong: "Mucho" },
    rope: "De qué cuelga", ropes: { none: "Sin cuerda", short: "Cuerda corta", long: "Cuerda larga" },
    joins: "Al soltarlo se queda con vos y pelea tirando bolas de luz. Da 30.000 al terminar la misión.", rumi: "Camina sola. Si le disparás a la mochila suelta algo, y al tocarla da lo último y 30.000 al terminar la misión, si todavía le queda algo.",
    howmany: "Cuántos da", howmanywho: "Cuántos salen, cada uno con lo suyo",
    goback: n => `Sale solo si volvés hasta acá con ${n} ${n === 1 ? "pelea ganada" : "peleas ganadas"}. La primera vez que pasás, no está.`, onlyafter: n => `Aparece con ${n} ${n === 1 ? "pelea ganada" : "peleas ganadas"}.`,
    withover: n => n === 1 ? "Con 1 pelea ganada" : `Con ${n} peleas ganadas`,
    playover: n => `Jugar acá con ${n} ${n === 1 ? "ganada" : "ganadas"}`,
    count: n => n === 1 ? "1 tuyo" : `${n} tuyos`
  },
  en: {
    safe: "Invincible", play: "Play from here", again: "Play again", first: "Getting the game ready for the first time…", starting: "Starting the game…", stop: "Close the game",
    theirs: "The game's", things: "Prisoners and items", fights: "Fights", fightname: "Fight", floors: "Floors", mission: "Mission", dungeon: "Dungeon", part: "Part",
    soldiers: "Soldiers", others: "Others", sea: "Of the water", vehicles: "Vehicles", undo: "Undo (Ctrl+Z)", redo: "Redo (Ctrl+Y)", zoomin: "Zoom in", zoomout: "Zoom out", fit: "See the whole level",
    idle: "Drag an enemy onto the level. Drag the background to move, and use the wheel to zoom.", stamp: (n, wave) => `${n}: click where you want it${wave ? `, for wave ${wave}` : ""}. Escape to let go.`,
    link: "Click on the enemy of yours that has to die first. Escape to cancel.",
    color: "Color", colors: ["Green", "Yellow", "Blue", "Red"], look: "Looks to the", left: "Left", right: "Right",
    crew: "Who comes out once broken", crews: { any: "At random", soldier: "A soldier", rocket: "One with a rocket", nobody: "Nobody" }, crewcolor: "Color of who comes out",
    start: "What it is doing", starts: { stand: "Alert", chat: "Chatting", lookout: "On the look-out", cover: "Behind cover", prone: "Lying down" },
    from: "How it comes in", froms: { place: "Already there", left: "From the left", right: "From the right", sky: "Falls from above" }, times: "How many come", endless: "No end", wait: "Wait between them",
    seconds: n => n === 1 ? "1 second" : `${n} seconds`, when: "When it comes", near: "As you get there", after: "Once another dies", infight: "In the fight", afterwho: n => `It waits for this to die: ${n}`,
    copy: "Duplicate", remove: "Delete", original: "This one is the game's and cannot be changed.", free: "It is the game's, and this one can be changed: drag it to move it, or take it out.", takeout: "Take it out", takenout: "It is the game's and you took it out: it does not appear.", alone: "It comes as you get near.", comes: (fight, n) => n ? `It comes in ${fight.toLowerCase()}, in wave ${n}.` : `It comes at the end of ${fight.toLowerCase()}.`, mineof: "Copy it as mine",
    fight: "The camera stays here until they are all dead. Each wave comes once the last one is over.", fightof: n => `Fight ${n}`, wave: "Wave", waveof: n => `Wave ${n}`,
    addhere: "Add one of yours", joining: n => `Choose an enemy from the list and click where you want it: it comes in wave ${n}. Escape to cancel.`, nobody: "Those already there",
    waits: "The wave is not over until it dies.", nearest: "By the nearest side", staying: "It does not move: it is there from before, and the wave is not over until it dies.", unending: "They keep coming until the wave is over. The fight does not wait for them.", sky: "It comes down on a parachute over this place.", water: "It only works in water.", covered: "It needs a step right ahead, 16 to 24 tall.",
    flag: "You start here", failed: "It did not work: ", full: n => `A part holds up to ${n}.`, lost: "the editor was closed. Open editor.cmd again.", wrong: "Some lines of spawns.txt make no sense and are lost on saving: ",
    givers: "Prisoners and hidden places", gives: "What it gives", has: "In the game it has", now: "Now it gives", instead: "Put in its place", asitwas: "Leave it as in the game", card: name => `the card ${name}`, other: "something else", nothing: "In the arcade modes cards do nothing: a good place for something else.",
    unseen: "It is not seen in the game: put it over something drawn that could break, at the height of a shot.", size: "Size", sizes: { small: "Small", medium: "Medium", large: "Large" }, tough: "What it takes", toughs: { weak: "Little", normal: "Normal", strong: "A lot" },
    rope: "What it hangs from", ropes: { none: "No rope", short: "Short rope", long: "Long rope" },
    joins: "Once free he stays with you and fights with balls of light. He gives 30,000 at the end of the mission.", rumi: "She walks by herself. Shot in her pack she drops things, and touched she gives the last one, and 30,000 at the end of the mission if she still had something left.",
    howmany: "How many it gives", howmanywho: "How many come out, each with its own",
    goback: n => `It only comes if you go back there with ${n} ${n === 1 ? "fight" : "fights"} won. It is not there the first time you go by.`, onlyafter: n => `It is there with ${n} ${n === 1 ? "fight" : "fights"} won.`,
    withover: n => `With ${n} won`,
    playover: n => `Play here with ${n} won`,
    count: n => n === 1 ? "1 of yours" : `${n} of yours`
  }
};
const LANG = (navigator.language || "es").toLowerCase().startsWith("es") ? "es" : "en", T = TEXT[LANG];
document.documentElement.lang = LANG;
