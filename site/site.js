// ImagiBuddy's website: the language switch, the pets that look at you, and the small demos. No libraries, and nothing
// is loaded from anywhere else. Without this script the page still reads in full, in English.
(() => {
  const $ = (s, r = document) => r.querySelector(s), $$ = (s, r = document) => [...r.querySelectorAll(s)];
  const root = document.documentElement, P = window.PETS;
  const lang = () => root.lang, t = (nl, en) => (lang() === "nl" ? nl : en);
  const pair = (nl, en) => `<span lang="nl">${nl}</span><span lang="en">${en}</span>`;
  let moving = !matchMedia("(prefers-reduced-motion: reduce)").matches;

  // ---- pets: a sprite sheet drawn on a canvas ----
  const sheets = {};
  const load = sp => (sheets[sp] ||= new Promise((ok, no) => {
    const im = new Image();
    im.onload = () => ok(im); im.onerror = no;
    im.src = `img/pets/${sp}.webp`;
  }));
  const EYES = { panda: 62, giraffe: 40, groundhog: 62, flamingo: 27, cheetah: 66, duck: 60, dragon: 62 };  // eye height in the cell

  class Pet {
    constructor(el) {
      this.el = el; this.species = el.dataset.pet; this.gaze = [3, 1]; this.closed = false; this.act = null;
      this.c = document.createElement("canvas");
      this.c.width = P.w; this.c.height = P.h;
      this.c.setAttribute("role", "img");
      this.g = this.c.getContext("2d");
      this.c.addEventListener("click", () => this.play(this.el.dataset.tap || this.tricks()[0]));
      this.blinkSoon();
    }
    tricks() { return Object.keys(P.sheets[this.species]).filter(k => k !== "eat" && k !== "drink"); }
    async show(sp, then) {
      this.species = sp; this.act = null;
      const im = await load(sp);
      if (this.species !== sp) return;          // another one was picked meanwhile
      this.sheet = im; this.drawn = -1;
      if (!this.c.isConnected) this.el.replaceChildren(this.c);
      this.draw();
      if (then) this.play(then);
    }
    frame() {
      if (this.act) return this.act.first + this.act.i;
      const [w, h] = P.gaze;
      return this.gaze[1] * w + this.gaze[0] + (this.closed ? w * h : 0);
    }
    draw() {
      const f = this.frame();
      if (!this.sheet || f === this.drawn) return;
      this.drawn = f;
      this.g.clearRect(0, 0, P.w, P.h);
      this.g.drawImage(this.sheet, f % P.cols * P.w, Math.floor(f / P.cols) * P.h, P.w, P.h, 0, 0, P.w, P.h);
    }
    play(name) {
      const a = P.sheets[this.species][name];
      if (!a || !this.sheet) return;
      clearInterval(this.timer);
      this.act = { first: a[0], i: 0 };
      this.draw();
      this.timer = setInterval(() => {
        if (!this.act || ++this.act.i >= a[1]) { this.act = null; clearInterval(this.timer); }
        this.draw();
      }, P.step);
    }
    look(x, y) {
      const r = this.c.getBoundingClientRect();
      if (!r.width || r.bottom < 0 || r.top > innerHeight) return;
      const dx = (x - r.left - r.width / 2) / (r.width / 2), dy = (y - r.top - r.height * EYES[this.species] / P.h) / r.height;
      const step = [0.12, 0.45, 0.95].filter(v => Math.abs(dx) > v).length;
      this.gaze = [3 + Math.sign(dx) * step, dy < -0.18 ? 0 : dy > 0.3 ? 2 : 1];
      this.draw();
    }
    blinkSoon() {
      setTimeout(() => {
        if (moving && !this.act && !document.hidden) {
          this.closed = true; this.draw();
          setTimeout(() => { this.closed = false; this.draw(); }, 130);
        }
        this.blinkSoon();
      }, 2200 + Math.random() * 3200);
    }
  }

  const pets = $$("[data-pet]").map(el => new Pet(el));
  const [oreo, chosen] = pets;
  oreo.show("panda");
  let lastLook = 0;
  const looking = e => { lastLook = Date.now(); pets.forEach(p => p.sheet && p.look(e.clientX, e.clientY)); };
  addEventListener("pointermove", looking, { passive: true });
  addEventListener("pointerdown", looking, { passive: true });
  setInterval(() => {                           // nobody to look at: look around
    if (!moving || document.hidden || Date.now() - lastLook < 4000) return;
    pets.forEach(p => { p.gaze = [1 + Math.floor(Math.random() * 5), 1]; p.draw(); });
  }, 2600);

  let nth = 0;
  $$("[data-do]").forEach(b => b.addEventListener("click", () => {
    const tricks = oreo.tricks();
    oreo.play(b.dataset.do === "trick" ? tricks[nth++ % tricks.length] : b.dataset.do);
  }));

  // ---- the animals ---- (sky and ground: each world's DAY colours in src/species/)
  const ANIMALS = {
    giraffe: ["Giraf", "Giraffe", "Woont op de savanne.", "Lives on the savanna.", "acaciablaadjes", "acacia leaves", "wortel", "carrot", "#94cfef", "#d6b66b"],
    groundhog: ["Bosmarmot", "Groundhog", "Woont in de wei.", "Lives in the meadow.", "klaver", "clover", "aardbei", "strawberry", "#94cfef", "#63d373"],
    flamingo: ["Flamingo", "Flamingo", "Woont in een tropische lagune.", "Lives in a tropical lagoon.", "garnalen", "shrimp", "watermeloen", "watermelon", "#8cd3ef", "#5ad3c6"],
    cheetah: ["Cheeta", "Cheetah", "Woont op de gouden vlakte.", "Lives on the golden plains.", "steak", "steak", "visje", "a little fish", "#a5cfef", "#d6b263"],
    duck: ["Eend", "Duck", "Woont in het moeras.", "Lives in the marsh.", "brood", "bread", "maïs", "corn", "#adc7c6", "#63795a"],
    dragon: ["Draak", "Dragon", "Woont in de drakenbergen.", "Lives in the dragon peaks.", "chilipeper", "chili pepper", "geroosterde marshmallow", "toasted marshmallow", "#94cbff", "#846d9c"],
    panda: ["Panda", "Panda", "Woont in het bamboebos.", "Lives in the bamboo grove.", "bamboe", "bamboo", "appel", "apple", "#add7ef", "#5a9e63"],
  };
  const HEAD = { giraffe: -5, groundhog: -24, flamingo: -8, cheetah: -10, duck: -8, dragon: -10, panda: -10 };   // the face in its tile
  const pick = (sp, act) => {
    const a = ANIMALS[sp], s = $(".animals");
    s.style.setProperty("--sky", a[8]); s.style.setProperty("--earth", a[9]);
    $("#about").innerHTML = `<h3>${pair(a[0], a[1])}</h3><p>${pair(a[2], a[3])}</p><div class="menu">
      <div><img src="img/food/${sp}_food.webp" width="40" height="40" alt="">${pair(a[4], a[5])}</div>
      <div><img src="img/food/${sp}_snack.webp" width="40" height="40" alt="">${pair(a[6], a[7])}</div></div>`;
    $$(".tile").forEach(b => b.setAttribute("aria-pressed", b.dataset.sp === sp));
    chosen.show(sp, act);
    labels();
  };
  for (const sp in ANIMALS) {
    const b = document.createElement("button");
    b.type = "button"; b.className = "tile"; b.dataset.sp = sp;
    b.innerHTML = `<span style="background-image:url(img/pets/${sp}.still.webp);background-position:50% ${HEAD[sp]}px"></span>`;
    b.addEventListener("click", () => pick(sp, moving ? Object.keys(P.sheets[sp]).find(k => k !== "eat" && k !== "drink") : null));
    $("#tiles").append(b);
  }

  // ---- the egg ----
  const egg = $("#egg"), eggImg = $("img", egg), bubble = $(".bubble", egg);
  let taps = 0, again;
  egg.addEventListener("click", () => {
    if (taps >= 4) return;
    taps++;
    bubble.hidden = false;
    if (taps < 4) {
      eggImg.src = `img/grow/egg${taps}.webp`;
      bubble.textContent = t("Tik, tik!", "Tap, tap!");
      return;
    }
    bubble.textContent = t("Hoera, ik ben er!", "Hooray, I'm here!");
    const keep = eggImg.style.cssText;
    eggImg.src = "img/grow/baby.webp"; eggImg.style.cssText = "--w:66;--h:85"; eggImg.classList.add("hop");
    clearTimeout(again);
    again = setTimeout(() => {
      taps = 0; bubble.hidden = true;
      eggImg.classList.remove("hop"); eggImg.src = "img/grow/egg0.webp"; eggImg.style.cssText = keep;
    }, 5000);
  });

  // ---- the grove ----
  const days = $("#days"), GROWS = [
    ["Een nieuwe tuin, met alleen gras.", "A new garden, with only grass."], ["De eerste bloem!", "The first flower!"],
    ["Er komt een bloem bij.", "One more flower."], ["Een vijver!", "A pond!"], ["Er komt een bloem bij.", "One more flower."],
    ["Een schommel!", "A swing!"], ["Er komt een bloem bij.", "One more flower."], ["Er komt een bloem bij.", "One more flower."],
    ["Een boomhut! De tuin is volgroeid.", "A treehouse! The garden is fully grown."]];
  const grow = () => {
    const d = +days.value;
    $("#grove").src = `img/screens/grove${d}.webp`;
    $$(".slide .n").forEach(n => (n.textContent = d));
    days.style.setProperty("--at", `${d / 8 * 100}%`);
    $("#unlock").innerHTML = pair(...GROWS[d]);
  };
  days.addEventListener("input", grow);
  const fetchGroves = () => { for (let i = 0; i < 9; i++) new Image().src = `img/screens/grove${i}.webp`; };

  // ---- moving screens: only while they are in view, and only if motion is wanted ----
  const visible = new Set();
  const clip = im => {
    const n = im.dataset.clip, src = n ? `img/screens/${n}${moving && visible.has(im) ? ".anim" : ""}.webp` : null;
    if (src && im.getAttribute("src") !== src) im.src = src;
  };
  const seen = new IntersectionObserver(es => es.forEach(e => {
    visible[e.isIntersecting ? "add" : "delete"](e.target); clip(e.target);
  }), { rootMargin: "80px" });
  $$("[data-clip]").forEach(im => seen.observe(im));

  const MOVES = { wake: 1, butterfly: 1 };
  $$("#hours button").forEach(b => b.addEventListener("click", () => {
    const n = b.dataset.hour, im = $("#hour");
    $$("#hours button").forEach(o => o.setAttribute("aria-pressed", o === b));
    if (MOVES[n]) { im.dataset.clip = n; clip(im); } else { delete im.dataset.clip; im.src = `img/screens/${n}.webp`; }
    labels();
  }));
  $("#motion").addEventListener("click", () => { moving = !moving; $$("[data-clip]").forEach(clip); labels(); });

  const near = (el, then) => new IntersectionObserver((es, o) => {
    if (es.some(e => e.isIntersecting)) { o.disconnect(); then(); }
  }, { rootMargin: "600px" }).observe(el);
  near($("#chosen"), () => chosen.sheet || pick("dragon"));
  near($("#grove"), fetchGroves);

  // ---- stars above and below the last part, clear of its words ----
  let seed = 11;
  const rnd = () => (seed = seed * 16807 % 2147483647) / 2147483647;
  $$(".stars").forEach(s => (s.innerHTML = Array.from({ length: 26 }, () => `<i style="left:${(rnd() * 99).toFixed(1)}%;top:${(rnd() * 100).toFixed(1)}%"></i>`).join("")));

  // ---- language ----
  function labels() {
    $$("[data-lang]").forEach(b => b.setAttribute("aria-pressed", b.dataset.lang === lang()));
    document.title = t("ImagiBuddy: je eigen virtuele huisdier", "ImagiBuddy: your own virtual pet");
    $("#motion").textContent = moving ? t("Zet beweging stil", "Pause motion") : t("Laat bewegen", "Play motion");
    egg.setAttribute("aria-label", t(egg.dataset.nl, egg.dataset.en));
    oreo.c.setAttribute("aria-label", t("Oreo de panda", "Oreo the panda"));
    chosen.c.setAttribute("aria-label", t(ANIMALS[chosen.species][0], ANIMALS[chosen.species][1]));
    $("#tiles").setAttribute("aria-label", t("Kies een dier", "Choose an animal"));
    $$(".tile").forEach(b => b.setAttribute("aria-label", t(ANIMALS[b.dataset.sp][0], ANIMALS[b.dataset.sp][1])));
    $("#grove").alt = t("De tuin op het toestel", "The garden on the device");
    const on = $("#hours [aria-pressed=true] > span:last-child");
    $("#hour").alt = $(`[lang=${lang()}]`, on).textContent;
    $$(".new figure").forEach(f => ($("img", f).alt = $(`b [lang=${lang()}]`, f).textContent));
  }
  $$("[data-lang]").forEach(b => b.addEventListener("click", () => {
    root.lang = b.dataset.lang;
    try { localStorage.setItem("lang", root.lang); } catch (e) { /* private mode */ }
    labels();
  }));
  grow();
  labels();
})();
