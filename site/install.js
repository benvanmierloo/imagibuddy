// Puts ImagiBuddy on a board over USB, from the page (Web Serial: Chrome and Edge on a computer). Two ways, and only
// "new" can erase: "update" writes the app partition alone, after checking that the board already has ImagiBuddy's
// partition table, so the saved pets stay. Files and checksums: firmware.json (tools/site/firmware.py).
const box = document.querySelector("#install"), $ = s => box.querySelector(s), $$ = s => [...box.querySelectorAll(s)];
const say = (en, nl) => { $(".status").innerHTML = `<span lang="en">${en}</span><span lang="nl">${nl}</span>`; };
const bar = $("progress"), ask = $(".ask"), choices = $(".choices");
const AT = { new: 0x0, update: 0x10000 }, TABLE = [0x8000, 0xc00];

class Stop extends Error { constructor(en, nl) { super(en); this.say = [en, nl]; } }   // an error we can explain

// after() only lets go of the reset line, so pull it first. The library still holds BOOT (DTR) from connecting: let go
// of that before, or the board starts as if someone holds the button.
async function restart(esp, transport) {
  await transport.setDTR(false);
  await transport.setRTS(true);
  await new Promise(ok => setTimeout(ok, 100));
  await esp.after();
}

async function get(kind) {
  const sorry = new Stop("The download failed, and nothing on the board was changed. Try again in a minute.",
    "Het downloaden is mislukt. Er is niets veranderd op het bordje. Probeer het zo meteen opnieuw.");
  try {
    const list = await (await fetch("firmware.json", { cache: "no-cache" })).json();
    const data = new Uint8Array(await (await fetch(`firmware/${list[kind].file}`, { cache: "no-cache" })).arrayBuffer());
    const sum = [...new Uint8Array(await crypto.subtle.digest("SHA-256", data))].map(b => b.toString(16).padStart(2, "0")).join("");
    if (sum !== list[kind].sha256) throw sorry;
    return { version: list.version, table: list.table_md5, md5: list[kind].md5, data };
  } catch (e) { console.error(e); throw sorry; }
}

async function install(kind) {
  let port, transport, touched = false;
  const stay = e => e.preventDefault();         // the browser asks before the tab closes halfway
  try {
    try { port = await navigator.serial.requestPort(); } catch (e) {
      throw new Stop("No board was chosen. Is it missing from the list? Try another USB cable: some only charge.",
        "Er is geen bordje gekozen. Staat het niet in de lijst? Probeer een andere USB-kabel: sommige laden alleen op.");
    }
    busy(true);
    say("Downloading ImagiBuddy…", "ImagiBuddy downloaden…");
    const [{ ESPLoader, Transport }, fw] = await Promise.all([import("./vendor/esptool.js"), get(kind)]);

    say("Connecting to the board…", "Verbinden met het bordje…");
    transport = new Transport(port);
    const esp = new ESPLoader({ transport, baudrate: 115200 });
    try { await esp.main(); } catch (e) {
      console.error(e);
      throw e.name === "NetworkError" || e.name === "InvalidStateError"
        ? new Stop("The USB port is in use. Close other programs or tabs that use the board, and try again.",
          "De USB-poort is bezet. Sluit andere programma's of tabbladen die het bordje gebruiken en probeer opnieuw.")
        : new Stop("The board doesn't answer. Try again, and hold its BOOT button while it connects.",
          "Het bordje antwoordt niet. Probeer opnieuw en hou de BOOT-knop ingedrukt tijdens het verbinden.");
    }
    if (esp.chip.CHIP_NAME !== "ESP32")
      throw new Stop(`This is a different board (${esp.chip.CHIP_NAME}). ImagiBuddy needs an ESP32-32E.`,
        `Dit is een ander bordje (${esp.chip.CHIP_NAME}). ImagiBuddy heeft een ESP32-32E nodig.`);
    if (kind === "update" && await esp.flashMd5sum(...TABLE) !== fw.table) {
      await restart(esp, transport);
      throw new Stop("There is no ImagiBuddy on this board yet, so nothing was changed. Choose “New board” instead.",
        "Op dit bordje staat nog geen ImagiBuddy. Er is niets veranderd. Kies “Nieuw bordje”.");
    }

    addEventListener("beforeunload", stay);
    touched = true;
    if (kind === "new") {
      say("Erasing the board…", "Het bordje wissen…");
      await esp.eraseFlash();
    }
    say(`Installing version ${fw.version}. This takes about two minutes: leave the cable in and this tab open.`,
      `Versie ${fw.version} installeren. Dit duurt ongeveer twee minuten: laat de kabel zitten en dit tabblad open.`);
    bar.hidden = false; bar.value = 0;
    await esp.writeFlash({
      fileArray: [{ data: fw.data, address: AT[kind] }],
      flashMode: "keep", flashFreq: "keep", flashSize: "keep", eraseAll: false, compress: true,
      reportProgress: (_, done, all) => { bar.value = done / all; },
      calculateMD5Hash: () => fw.md5,           // the board's own checksum of what was written must match this
    });
    await restart(esp, transport);
    if (kind === "new") say("Done! The board restarts and shows a QR code. Scan it with your phone to set it up.",
      "Klaar! Het bordje start opnieuw en toont een QR-code. Scan die met je gsm om alles in te stellen.");
    else say(`Done! Version ${fw.version} is on it, and the pets are still there.`,
      `Klaar! Versie ${fw.version} staat erop, en de dieren zijn er nog.`);
  } catch (e) {
    console.error(e);
    if (e.say) say(...e.say);
    else if (!touched) say("Something went wrong before anything was changed. Unplug the board, plug it in and try again.",
      "Er ging iets mis voordat er iets veranderd was. Trek de kabel uit, steek hem weer in en probeer opnieuw.");
    else say("The installation stopped halfway. The board isn't broken: unplug it, plug it in and start again with the same button.",
      "Het installeren is halverwege gestopt. Het bordje is niet kapot: trek de kabel uit, steek hem weer in en begin opnieuw met dezelfde knop.");
  } finally {
    removeEventListener("beforeunload", stay);
    try { await transport?.disconnect(); } catch (e) { /* unplugged */ }
    bar.hidden = true;
    busy(false);
  }
}

function busy(on) { $$("button").forEach(b => (b.disabled = on)); }
function asking(on) { ask.hidden = !on; choices.hidden = on; $(on ? "[data-install=new]" : "[data-ask]").focus(); }

if ("serial" in navigator) {
  $(".can").hidden = false;
  $("[data-ask]").addEventListener("click", () => { $(".status").textContent = ""; asking(true); });
  $("[data-cancel]").addEventListener("click", () => asking(false));
  $$("[data-install]").forEach(b => b.addEventListener("click", () => {
    if (b.dataset.install === "new") asking(false);
    install(b.dataset.install);
  }));
} else $(".cannot").hidden = false;
